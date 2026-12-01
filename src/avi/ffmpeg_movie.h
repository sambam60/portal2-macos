// Native decoder for Bink 1 movies used by the macOS arm64 material backend.
#pragma once

#include <stddef.h>

class FFmpegMovie
{
public:
	static FFmpegMovie *Open( const char *path, const void *data, size_t size, bool audio );
	~FFmpegMovie();

	bool Ready() const;
	bool Update( bool loop );
	bool Seek( int frame ); // One-based, like IBik's current frame.
	void Pause( bool paused );
	void SetVolume( float volume );
	const unsigned char *Plane( int index, int &pitch ) const;

	int Width, Height, Frames, FrameRate, FrameRateDiv, FrameNum;

private:
	struct Decoder;
	explicit FFmpegMovie( Decoder *decoder );
	FFmpegMovie( const FFmpegMovie & ) = delete;
	FFmpegMovie &operator=( const FFmpegMovie & ) = delete;
	Decoder *m_decoder;
};
