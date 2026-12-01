#include "ffmpeg_movie.h"
#include <SDL.h>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/audio_fifo.h>
#include <libavutil/time.h>
#include <libswresample/swresample.h>
}
#include <algorithm>
#include <cstring>
#include <limits>
#include <memory>
#include <vector>

namespace
{
struct AudioTrack
{
	int index;
	AVCodecContext *codec = nullptr;
	SwrContext *resampler = nullptr;
	AVAudioFifo *fifo = nullptr;

	~AudioTrack()
	{
		av_audio_fifo_free( fifo );
		swr_free( &resampler );
		avcodec_free_context( &codec );
	}
};

AVCodecContext *OpenCodec( const AVStream *stream )
{
	const AVCodec *codec = avcodec_find_decoder( stream->codecpar->codec_id );
	AVCodecContext *context = codec ? avcodec_alloc_context3( codec ) : nullptr;
	if ( context && (avcodec_parameters_to_context( context, stream->codecpar ) < 0 ||
		avcodec_open2( context, codec, nullptr ) < 0) )
		avcodec_free_context( &context );
	return context;
}
}

struct FFmpegMovie::Decoder
{
	AVFormatContext *format = nullptr;
	AVIOContext *io = nullptr;
	AVCodecContext *video = nullptr;
	AVFrame *picture = av_frame_alloc();
	AVFrame *samples = av_frame_alloc();
	AVPacket *packet = av_packet_alloc();
	int videoIndex = -1;
	int audioRate = 48000;
	SDL_AudioDeviceID device = 0;
	bool ownsAudio = false;
	std::vector<std::unique_ptr<AudioTrack>> tracks;
	std::vector<float> converted, mixed;
	std::vector<unsigned char> bytes;
	int64_t pos = 0;
	int64_t nextFrameTime = 0, pauseTime = 0;
	float volume = 1.0f;
	bool firstFrame = true;

	~Decoder()
	{
		if ( device )
			SDL_CloseAudioDevice( device );
		if ( ownsAudio )
			SDL_QuitSubSystem( SDL_INIT_AUDIO );
		av_frame_free( &picture );
		av_frame_free( &samples );
		av_packet_free( &packet );
		avcodec_free_context( &video );
		avformat_close_input( &format );
		if ( io )
		{
			av_freep( &io->buffer );
			avio_context_free( &io );
		}
	}

	static int Read( void *opaque, uint8_t *dest, int count )
	{
		Decoder &d = *static_cast<Decoder *>(opaque);
		count = std::min<int64_t>( count, d.bytes.size() - d.pos );
		if ( !count )
			return AVERROR_EOF;
		memcpy( dest, d.bytes.data() + d.pos, count );
		d.pos += count;
		return count;
	}

	static int64_t SeekBytes( void *opaque, int64_t offset, int origin )
	{
		Decoder &d = *static_cast<Decoder *>(opaque);
		int64_t size = d.bytes.size();
		origin &= ~AVSEEK_FORCE;
		if ( origin == AVSEEK_SIZE )
			return size;
		int64_t base;
		switch ( origin )
		{
		case SEEK_SET: base = 0; break;
		case SEEK_CUR: base = d.pos; break;
		case SEEK_END: base = size; break;
		default: return AVERROR(EINVAL);
		}
		if ( offset < -base || offset > size - base )
			return AVERROR(EINVAL);
		return d.pos = base + offset;
	}

	bool OpenInput( const char *path, const void *data, size_t size )
	{
		if ( !packet || !picture || !samples )
			return false;
		if ( data )
		{
			const uint8_t *base = static_cast<const uint8_t *>(data);
			bytes.assign( base, base + size );
			format = avformat_alloc_context();
			uint8_t *buffer = static_cast<uint8_t *>(av_malloc( 32768 ));
			io = buffer ? avio_alloc_context( buffer, 32768, 0, this, Read, nullptr, SeekBytes ) : nullptr;
			if ( !io )
				av_free( buffer );
			if ( !io || !format )
				return false;
			format->pb = io;
			format->flags |= AVFMT_FLAG_CUSTOM_IO;
		}
		const AVInputFormat *bink = av_find_input_format( "bink" );
		if ( !bink || avformat_open_input( &format, path, bink, nullptr ) < 0 ||
			avformat_find_stream_info( format, nullptr ) < 0 )
			return false;
		videoIndex = av_find_best_stream( format, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0 );
		if ( videoIndex < 0 )
			return false;
		video = OpenCodec( format->streams[videoIndex] );
		return video != nullptr;
	}

	void OpenAudio()
	{
		for ( unsigned i = 0; i < format->nb_streams; ++i )
		{
			AVStream *stream = format->streams[i];
			if ( stream->codecpar->codec_type != AVMEDIA_TYPE_AUDIO )
				continue;
			std::unique_ptr<AudioTrack> track( new AudioTrack );
			track->index = i;
			track->codec = OpenCodec( stream );
			if ( !track->codec )
				continue;
			AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
			if ( swr_alloc_set_opts2( &track->resampler, &stereo, AV_SAMPLE_FMT_FLT, audioRate,
				&track->codec->ch_layout, track->codec->sample_fmt, track->codec->sample_rate, 0, nullptr ) < 0 ||
				swr_init( track->resampler ) < 0 )
				continue;
			track->fifo = av_audio_fifo_alloc( AV_SAMPLE_FMT_FLT, 2, 1024 );
			if ( track->fifo )
				tracks.push_back( std::move( track ) );
		}
		if ( tracks.empty() || SDL_InitSubSystem( SDL_INIT_AUDIO ) < 0 )
			return;
		ownsAudio = true;
		SDL_AudioSpec spec = {};
		spec.freq = audioRate;
		spec.format = AUDIO_F32SYS;
		spec.channels = 2;
		spec.samples = 1024;
		device = SDL_OpenAudioDevice( nullptr, 0, &spec, nullptr, 0 );
	}

	void DecodeAudio( AudioTrack &track )
	{
		if ( avcodec_send_packet( track.codec, packet ) < 0 )
			return;
		while ( avcodec_receive_frame( track.codec, samples ) == 0 )
		{
			int capacity = swr_get_out_samples( track.resampler, samples->nb_samples );
			if ( capacity <= 0 )
				continue;
			converted.resize( size_t(capacity) * 2 );
			uint8_t *out = reinterpret_cast<uint8_t *>(converted.data());
			int count = swr_convert( track.resampler, &out, capacity, samples->extended_data, samples->nb_samples );
			if ( count > 0 )
			{
				void *pcm = converted.data();
				av_audio_fifo_write( track.fifo, &pcm, count );
			}
		}
	}

	void QueueAudio()
	{
		if ( !device || tracks.empty() )
			return;
		int count = av_audio_fifo_size( tracks.front()->fifo );
		for ( const auto &track : tracks )
			count = std::min( count, av_audio_fifo_size( track->fifo ) );
		if ( count <= 0 )
			return;
		mixed.assign( size_t(count) * 2, 0 );
		converted.resize( mixed.size() );
		for ( const auto &track : tracks )
		{
			void *pcm = converted.data();
			av_audio_fifo_read( track->fifo, &pcm, count );
			for ( size_t i = 0; i < mixed.size(); ++i )
				mixed[i] += converted[i];
		}
		for ( float &sample : mixed )
			sample = std::max( -1.0f, std::min( 1.0f, sample * volume ) );
		SDL_QueueAudio( device, mixed.data(), mixed.size() * sizeof(float) );
	}

	bool ReadFrame()
	{
		while ( av_read_frame( format, packet ) >= 0 )
		{
			bool gotFrame = false;
			if ( packet->stream_index == videoIndex )
				gotFrame = avcodec_send_packet( video, packet ) == 0 && avcodec_receive_frame( video, picture ) == 0;
			else if ( device )
			{
				for ( const auto &track : tracks )
					if ( track->index == packet->stream_index )
						DecodeAudio( *track );
			}
			av_packet_unref( packet );
			if ( gotFrame )
				return picture->format == AV_PIX_FMT_YUV420P || picture->format == AV_PIX_FMT_YUVA420P;
		}
		return false;
	}

	bool Seek( int64_t timestamp )
	{
		if ( av_seek_frame( format, videoIndex, timestamp, AVSEEK_FLAG_BACKWARD ) < 0 )
			return false;
		avcodec_flush_buffers( video );
		if ( device )
			SDL_ClearQueuedAudio( device );
		for ( const auto &track : tracks )
		{
			avcodec_flush_buffers( track->codec );
			av_audio_fifo_reset( track->fifo );
			swr_close( track->resampler );
			if ( swr_init( track->resampler ) < 0 )
				return false;
		}
		return true;
	}
};

FFmpegMovie::FFmpegMovie( Decoder *decoder ) : FrameNum( 1 ), m_decoder( decoder )
{
	AVStream *stream = decoder->format->streams[decoder->videoIndex];
	AVRational rate = av_guess_frame_rate( decoder->format, stream, nullptr );
	Width = decoder->video->width;
	Height = decoder->video->height;
	FrameRate = rate.num;
	FrameRateDiv = rate.den;
	int64_t frames = stream->nb_frames;
	if ( frames <= 0 && rate.num > 0 && stream->duration > 0 )
		frames = av_rescale_q( stream->duration, stream->time_base, av_inv_q( rate ) );
	Frames = frames > 0 && frames <= std::numeric_limits<int>::max() ? int(frames) : 0;
}

FFmpegMovie::~FFmpegMovie() { delete m_decoder; }

FFmpegMovie *FFmpegMovie::Open( const char *path, const void *data, size_t size, bool audio )
{
	std::unique_ptr<Decoder> d( new Decoder );
	if ( !d->OpenInput( path, data, size ) )
		return nullptr;
	std::unique_ptr<FFmpegMovie> movie( new FFmpegMovie( d.release() ) );
	if ( !movie->Frames || movie->FrameRate <= 0 || movie->FrameRateDiv <= 0 )
		return nullptr;
	if ( audio )
		movie->m_decoder->OpenAudio();
	if ( !movie->m_decoder->ReadFrame() )
		return nullptr;
	return movie.release();
}

bool FFmpegMovie::Ready() const
{
	return !m_decoder->pauseTime && av_gettime_relative() >= m_decoder->nextFrameTime;
}

bool FFmpegMovie::Update( bool loop )
{
	Decoder &d = *m_decoder;
	if ( !Ready() )
		return true;
	if ( !d.firstFrame && FrameNum == Frames )
	{
		if ( !loop || !Seek( 1 ) )
			return false;
	}
	if ( !d.firstFrame )
	{
		if ( !d.ReadFrame() )
			return false;
		++FrameNum;
	}
	d.firstFrame = false;
	d.QueueAudio();
	if ( d.device )
		SDL_PauseAudioDevice( d.device, 0 );
	int64_t now = av_gettime_relative();
	int64_t duration = av_rescale( 1000000, FrameRateDiv, FrameRate );
	d.nextFrameTime = d.nextFrameTime ? std::max( d.nextFrameTime + duration, now ) : now + duration;
	return true;
}

bool FFmpegMovie::Seek( int frame )
{
	Decoder &d = *m_decoder;
	frame = std::max( 1, std::min( Frames, frame ) );
	AVStream *stream = d.format->streams[d.videoIndex];
	AVRational interval = { FrameRateDiv, FrameRate };
	int64_t timestamp = av_rescale_q( frame - 1, interval, stream->time_base );
	if ( !d.Seek( timestamp ) )
		return false;
	for ( ;; )
	{
		if ( !d.ReadFrame() )
			return false;
		if ( d.picture->pts >= timestamp || d.picture->pts == AV_NOPTS_VALUE )
			break;
		for ( const auto &track : d.tracks )
			av_audio_fifo_reset( track->fifo );
	}
	FrameNum = frame;
	d.firstFrame = true;
	d.nextFrameTime = 0;
	return true;
}

void FFmpegMovie::Pause( bool paused )
{
	Decoder &d = *m_decoder;
	if ( paused == (d.pauseTime != 0) )
		return;
	int64_t now = av_gettime_relative();
	if ( paused )
		d.pauseTime = now;
	else
	{
		if ( d.nextFrameTime )
			d.nextFrameTime += now - d.pauseTime;
		d.pauseTime = 0;
	}
	if ( d.device )
		SDL_PauseAudioDevice( d.device, paused );
}

void FFmpegMovie::SetVolume( float volume ) { m_decoder->volume = volume; }

const unsigned char *FFmpegMovie::Plane( int index, int &pitch ) const
{
	pitch = m_decoder->picture->linesize[index];
	return m_decoder->picture->data[index];
}
