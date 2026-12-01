// Compare selected frames with FFmpeg's command-line decoder via run_movie.sh.
#include "../../avi/ffmpeg_movie.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <thread>
#include <vector>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #test); return 1; } } while (0)

static bool WriteFrame( FFmpegMovie &movie, FILE *out )
{
	for ( int i = 0; i < 3; ++i )
	{
		int pitch;
		const unsigned char *p = movie.Plane( i, pitch );
		int w = i ? (movie.Width + 1) / 2 : movie.Width;
		int h = i ? (movie.Height + 1) / 2 : movie.Height;
		for ( int y = 0; y < h; ++y, p += pitch )
			if ( fwrite( p, 1, w, out ) != size_t(w) )
				return false;
	}
	return true;
}

int main( int argc, char **argv )
{
	CHECK( argc == 3 );
	std::ifstream input( argv[1], std::ios::binary );
	CHECK( input );
	std::vector<char> bytes( (std::istreambuf_iterator<char>( input )), {} );
	for ( int cached = 0; cached <= 1; ++cached )
	{
		std::unique_ptr<FFmpegMovie> movie( FFmpegMovie::Open( cached ? nullptr : argv[1],
			cached ? bytes.data() : nullptr, cached ? bytes.size() : 0, !cached ) );
		CHECK( movie && movie->Frames >= 100 );
		FILE *out = fopen( argv[2], cached ? "ab" : "wb" );
		CHECK( out && movie->FrameNum == 1 && movie->Ready() && WriteFrame( *movie, out ) );
		movie->Pause( true );
		CHECK( !movie->Ready() && movie->Update( false ) && movie->FrameNum == 1 );
		movie->Pause( false );
		CHECK( movie->Update( false ) );
		CHECK( movie->Seek( 100 ) && movie->FrameNum == 100 && WriteFrame( *movie, out ) );
		for ( int i = 0; i < 10; ++i )
		{
			while ( !movie->Ready() )
				std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
			CHECK( movie->Update( false ) && movie->FrameNum == 100 + i );
		}
		CHECK( movie->Seek( movie->Frames ) && movie->Update( false ) );
		while ( !movie->Ready() )
			std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
		CHECK( !movie->Update( false ) && movie->Update( true ) && movie->FrameNum == 1 );
		CHECK( WriteFrame( *movie, out ) && fclose( out ) == 0 );
	}
}
