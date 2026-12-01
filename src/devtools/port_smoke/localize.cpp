// Load the game's interfaces and look up strings from the retail localization files.
#include "filesystem.h"
#include "localize/ilocalize.h"
#include "tier0/icommandline.h"
#include "vstdlib/cvar.h"
#include <dlfcn.h>
#include <cstdio>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #test); return 1; } } while (0)

static CreateInterfaceFn fileFactory;
static void *Factory( const char *name, int *code )
{
	void *result = fileFactory( name, code );
	return result ? result : VStdLib_GetICVarFactory()( name, code );
}

static CreateInterfaceFn LoadFactory( const char *path )
{
	void *module = dlopen( path, RTLD_NOW );
	if ( !module )
		fprintf( stderr, "%s\n", dlerror() );
	return module ? (CreateInterfaceFn)dlsym( module, "CreateInterface" ) : NULL;
}

int main( int argc, char **argv )
{
	CHECK( argc == 4 );
	CommandLine()->CreateCmdLine( argc, argv );
	fileFactory = LoadFactory( "../game/bin/filesystem_stdio.dylib" );
	CreateInterfaceFn locFactory = LoadFactory( "../game/bin/localize.dylib" );
	CHECK( fileFactory && locFactory );
	IFileSystem *fs = (IFileSystem *)fileFactory( FILESYSTEM_INTERFACE_VERSION, NULL );
	ILocalize *loc = (ILocalize *)locFactory( LOCALIZE_INTERFACE_VERSION, NULL );
	CHECK( fs && fs->Connect( Factory ) && fs->Init() == INIT_OK );
	fs->AddSearchPath( argv[1], "GAME" );
	CHECK( loc && loc->Connect( Factory ) && loc->Init() == INIT_OK );
	CHECK( loc->AddFile( "resource/basemodui_english.txt", "GAME" ) );
	CHECK( !strcmp( loc->FindAsUTF8( "#L4D360UI_AudioVideo" ), "AUDIO/VIDEO" ) );
	CHECK( loc->AddFile( "resource/basemodui_%language%.txt", "GAME", true ) );
	CHECK( !strcmp( loc->FindAsUTF8( "#L4D360UI_AudioVideo" ), "AUDIO/VIDÉO" ) );
	const wchar_t *frequency = loc->GetAsianFrequencySequence( "japanese" );
	CHECK( frequency && !wcsncmp( frequency, L"。いの", 3 ) && wcslen( frequency ) == 320 );
	wchar_t wide[16];
	char utf8[24];
	CHECK( loc->ConvertANSIToUnicode( "é🙂", wide, sizeof(wide) ) == 3 );
	CHECK( loc->ConvertUnicodeToANSI( wide, utf8, sizeof(utf8) ) == 7 && !strcmp( utf8, "é🙂" ) );
	loc->ConstructString( wide, sizeof(wide), L"%s2 %s1", 2, L"A", L"B" );
	CHECK( !wcscmp( wide, L"B A" ) );
	puts( "Loaded English and French menu strings, Japanese glyphs and formatted Unicode text." );
	loc->Shutdown();
	loc->Disconnect();
	fs->Shutdown();
	fs->Disconnect();
}
