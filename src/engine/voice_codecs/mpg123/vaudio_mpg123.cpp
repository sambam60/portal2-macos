// MP3 decoding for the macOS port through Source's streaming audio interface.
#include "vaudio/ivaudio.h"
#include <mpg123.h>
#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstring>

class MP3Stream final : public IAudioStream
{
public:
	explicit MP3Stream( IAudioStreamEvent *source ) : source( source ) {}
	~MP3Stream() override { mpg123_delete( decoder ); }

	bool Open()
	{
		decoder = mpg123_new( nullptr, nullptr );
		if ( !decoder )
			return false;
		mpg123_param( decoder, MPG123_ADD_FLAGS, MPG123_NO_PEEK_END | MPG123_FORCE_SEEKABLE | MPG123_QUIET, 0 );
		mpg123_format_none( decoder );
		const long *rates;
		size_t count;
		mpg123_rates( &rates, &count );
		for ( size_t i = 0; i < count; ++i )
			mpg123_format( decoder, rates[i], MPG123_MONO | MPG123_STEREO, MPG123_ENC_SIGNED_16 );

		int encoding;
		return mpg123_replace_reader_handle( decoder, Read, Seek, nullptr ) == MPG123_OK &&
			mpg123_open_handle( decoder, this ) == MPG123_OK &&
			mpg123_getformat( decoder, &rate, &channels, &encoding ) == MPG123_OK &&
			encoding == MPG123_ENC_SIGNED_16;
	}

	int Decode( void *buffer, unsigned int size ) override
	{
		size_t bytes = 0;
		mpg123_read( decoder, static_cast<unsigned char *>(buffer), size, &bytes );
		return static_cast<int>(bytes);
	}
	int GetOutputRate() override { return static_cast<int>(rate); }
	int GetOutputChannels() override { return channels; }
	int GetOutputBits() override { return 16; }
	unsigned int GetPosition() override { return static_cast<unsigned>(std::max<off_t>( 0, mpg123_tell( decoder ) )); }
	void SetPosition( unsigned int sample ) override { mpg123_seek( decoder, sample, SEEK_SET ); }

private:
	static ssize_t Read( void *opaque, void *buffer, size_t size )
	{
		auto &stream = *static_cast<MP3Stream *>(opaque);
		int count = static_cast<int>(std::min<size_t>( size, INT_MAX - stream.offset ));
		int got = stream.source->StreamRequestData( buffer, count, stream.offset );
		if ( got < 0 || got > count )
			return -1;
		stream.offset += got;
		return got;
	}

	static off_t Seek( void *opaque, off_t offset, int origin )
	{
		auto &stream = *static_cast<MP3Stream *>(opaque);
		if ( origin != SEEK_SET && origin != SEEK_CUR )
			return -1;
		int base = origin == SEEK_CUR ? stream.offset : 0;
		if ( offset < -base || offset > INT_MAX - base )
			return -1;
		stream.offset = base + static_cast<int>(offset);
		return stream.offset;
	}

	IAudioStreamEvent *source;
	mpg123_handle *decoder = nullptr;
	int offset = 0, channels = 0;
	long rate = 0;
};

class VAudio final : public IVAudio
{
public:
	IAudioStream *CreateMP3StreamDecoder( IAudioStreamEvent *source ) override
	{
		auto *stream = new MP3Stream( source );
		if ( stream->Open() )
			return stream;
		delete stream;
		return nullptr;
	}
	void DestroyMP3StreamDecoder( IAudioStream *stream ) override { delete stream; }
	void *CreateMilesAudioEngine() override { return nullptr; }
	void DestroyMilesAudioEngine( void * ) override {}
};

extern "C" void *CreateInterface( const char *name, int *status )
{
	bool match = std::strcmp( name, VAUDIO_INTERFACE_VERSION ) == 0;
	if ( status )
		*status = match ? 0 : 1;
	return match ? new VAudio : nullptr;
}
