// Exercise the staged game readers against retail content without starting a map.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <dlfcn.h>
#include "filesystem.h"
#include "scenefilecache/iscenefilecache.h"
#include "scenefilecache/sceneimagefile.h"
#include "tier0/icommandline.h"
#include "tier1/lzmadecoder.h"
#include "tier1/utlbuffer.h"
#include "tier1/utlstring.h"
#include "vaudio/ivaudio.h"
#include "vstdlib/cvar.h"

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "Check failed: %s (%d)\n", #test, __LINE__); return 1; } } while (0)

static CreateInterfaceFn fileFactory;
static void *Factory( const char *name, int *status )
{
	void *object = fileFactory( name, status );
	return object ? object : VStdLib_GetICVarFactory()( name, status );
}

static CreateInterfaceFn Load( const std::string &path )
{
	void *module = dlopen( path.c_str(), RTLD_NOW );
	if ( !module )
		fprintf( stderr, "%s\n", dlerror() );
	return module ? (CreateInterfaceFn)dlsym( module, "CreateInterface" ) : NULL;
}

class AudioFile : public IAudioStreamEvent
{
public:
	CUtlBuffer data;
	int StreamRequestData( void *dest, int bytes, int offset ) override
	{
		if ( offset >= 0 )
			position = offset;
		int count = std::min( bytes, std::max( 0, data.TellPut() - position ) );
		if ( count )
			memcpy( dest, (char *)data.Base() + position, count );
		position += count;
		return count;
	}
private:
	int position = 0;
};

static int CheckArchive( IFileSystem &fs, const std::string &content )
{
	CUtlBuffer image;
	CHECK( fs.ReadFile( (content + "/scenes/scenes.image").c_str(), NULL, image ) );
	const int length = image.TellPut();
	auto *base = (unsigned char *)image.Base();
	CHECK( length >= sizeof(SceneImageHeader_t) );
	auto *header = (SceneImageHeader_t *)base;
	CHECK( header->nId == SCENE_IMAGE_ID && header->nVersion == SCENE_IMAGE_VERSION );
	int start = header->nSceneEntryOffset, count = header->nNumScenes;
	CHECK( start > 0 && start <= length && count > 0 && size_t(count) <= (length - start) / sizeof(SceneImageEntry_t) );
	auto *entries = (SceneImageEntry_t *)(base + start);
	std::vector<unsigned char> scratch;
	CLZMA decoder;
	for ( int i = 0; i < count; ++i )
	{
		const auto &entry = entries[i];
		CHECK( !i || entries[i-1].crcFilename < entry.crcFilename );
		CHECK( entry.nDataOffset >= 0 && entry.nDataLength >= 4 && entry.nDataOffset <= length - entry.nDataLength );
		unsigned char *vcd = base + entry.nDataOffset;
		if ( decoder.IsCompressed( vcd ) )
		{
			CHECK( entry.nDataLength >= sizeof(lzma_header_t) );
			const auto *lz = (lzma_header_t *)vcd;
			CHECK( lz->lzmaSize <= entry.nDataLength - sizeof(*lz) && lz->actualSize >= 4 );
			scratch.resize( lz->actualSize );
			CHECK( decoder.Uncompress( vcd, scratch.data() ) == scratch.size() );
			vcd = scratch.data();
		}
		CHECK( memcmp( vcd, "bvcd", 4 ) == 0 );
	}
	printf( "%d compiled scenes passed the native directory and decompression checks.\n", count );
	return 0;
}

int main( int argc, char **argv )
{
	CHECK( argc == 3 );
	CommandLine()->CreateCmdLine( argc, argv );
	std::string bin = argv[1], content = argv[2];
	fileFactory = Load( bin + "/filesystem_stdio.dylib" );
	auto scenesFactory = Load( bin + "/scenefilecache.dylib" );
	auto audioFactory = Load( bin + "/vaudio_mpg123.dylib" );
	CHECK( fileFactory && scenesFactory && audioFactory );
	auto *fs = (IFileSystem *)fileFactory( FILESYSTEM_INTERFACE_VERSION, NULL );
	auto *scenes = (ISceneFileCache *)scenesFactory( SCENE_FILE_CACHE_INTERFACE_VERSION, NULL );
	auto *audio = (IVAudio *)audioFactory( VAUDIO_INTERFACE_VERSION, NULL );
	CHECK( fs && scenes && audio && fs->Connect( Factory ) && fs->Init() == INIT_OK );
	fs->AddSearchPath( content.c_str(), "GAME" );
	CHECK( CheckArchive( *fs, content ) == 0 );
	CHECK( scenes->Connect( Factory ) && scenes->Init() == INIT_OK );
	const char *opening = "scenes/npc/announcer/openingexercise01.vcd";
	SceneCachedData_t summary;
	CHECK( scenes->GetSceneCachedData( opening, &summary ) && summary.msecs == 13704 && summary.numSounds == 1 );
	auto sound = scenes->GetSceneString( scenes->GetSceneCachedSound( summary.sceneId, 0 ) );
	CHECK( sound && !stricmp( sound, "announcer.openingexercise01" ) );
	std::vector<byte> vcd( scenes->GetSceneBufferSize( opening ) );
	CHECK( vcd.size() >= 4 && scenes->GetSceneData( opening, vcd.data(), vcd.size() ) && !memcmp( vcd.data(), "bvcd", 4 ) );

	// DLC scene archives reuse the base game's voice asset.
	auto baseGame = bin + "/../portal2";
	fs->AddSearchPath( baseGame.c_str(), "GAME", PATH_ADD_TO_TAIL );
	AudioFile file;
	CHECK( fs->ReadFile( "sound/vo/announcer/openingexercise01.wav", "GAME", file.data ) );
	auto *stream = audio->CreateMP3StreamDecoder( &file );
	CHECK( stream && stream->GetOutputRate() == 44100 && stream->GetOutputChannels() == 1 && stream->GetOutputBits() == 16 );
	short samples[2048];
	int frames = 0, peak = 0, bytes;
	while ( (bytes = stream->Decode( samples, sizeof(samples) )) > 0 )
	{
		frames += bytes / sizeof(short);
		for ( int i = 0; i < int(bytes / sizeof(short)); ++i )
			peak = std::max( peak, abs(int(samples[i])) );
	}
	CHECK( frames > 13 * 44100 && frames < 15 * 44100 && peak > 100 );
	stream->SetPosition( 44100 );
	CHECK( stream->GetPosition() == 44100 && stream->Decode( samples, sizeof(samples) ) == sizeof(samples) );
	printf( "%s decoded %d mono PCM frames at 44.1 kHz, peak %d.\n", sound, frames, peak );
	audio->DestroyMP3StreamDecoder( stream );
	delete audio;
	scenes->Shutdown();
	scenes->Disconnect();
	CUtlVector<CUtlString> packs;
	fs->GetVPKFileNames( packs );
	for ( int i = 0; i < packs.Count(); ++i )
		fs->RemoveVPKFile( packs[i].String() );
	fs->Shutdown();
	fs->Disconnect();
	return 0;
}
