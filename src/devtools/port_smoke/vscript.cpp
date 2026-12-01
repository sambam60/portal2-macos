#include "mathlib/mathlib.h"
#include "tier1/utlbuffer.h"
#include "vscript/ivscript.h"
#include "tier0/icommandline.h"
#include "vstdlib/cvar.h"
#include <dlfcn.h>
#include <stdio.h>

class Counter
{
public:
	virtual int Twice( int n ) { return n * 2; }
};

BEGIN_SCRIPTDESC_ROOT( Counter, "Test native method dispatch" )
	DEFINE_SCRIPT_CONSTRUCTOR()
	DEFINE_SCRIPTFUNC( Twice, "Double an integer" )
END_SCRIPTDESC();

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #test); return 1; } } while (0)

static bool CallProbe( IScriptVM *vm )
{
	HSCRIPT fn = vm->LookupFunction( "probe" );
	if ( !fn || fn == INVALID_HSCRIPT )
		return false;
	ScriptVariant_t arg( 21 ), result;
	ScriptStatus_t status = vm->ExecuteFunction( fn, &arg, 1, &result, NULL, true );
	bool passed = status == SCRIPT_DONE && ((result.m_type == FIELD_INTEGER && result.m_int == 42)
		|| (result.m_type == FIELD_FLOAT && result.m_float == 42));
	vm->ReleaseValue( result );
	vm->ReleaseFunction( fn );
	return passed;
}

int main( int argc, char **argv )
{
	setbuf( stdout, NULL );
	CommandLine()->CreateCmdLine( argc, argv );
	MathLib_Init( 2.2f, 2.2f, 0, 2 );
	void *module = dlopen( "../game/bin/vscript.dylib", RTLD_NOW );
	if ( !module )
		fprintf( stderr, "%s\n", dlerror() );
	CHECK( module );
	CreateInterfaceFn factory = (CreateInterfaceFn)dlsym( module, "CreateInterface" );
	CHECK( factory );
	IScriptManager *manager = (IScriptManager *)factory( VSCRIPT_INTERFACE_VERSION, NULL );
	CHECK( manager && manager->Connect( VStdLib_GetICVarFactory() ) && manager->Init() == INIT_OK );

	IScriptVM *sq = manager->CreateVM( SL_SQUIRREL );
	CHECK( sq && sq->RegisterClass( GetScriptDescForClass( Counter ) ) );
	CHECK( sq->RegisterClass( GetScriptDescForClass( Counter ) ) );
	CHECK( sq->Run( "wideValue <- (1 << 40); function probe(n) { return wideValue == (1 << 40) ? Counter().Twice(RandomInt(n,n)) : -1; }" ) == SCRIPT_DONE );
	CHECK( CallProbe( sq ) );
	puts( "Squirrel compiled and called a native virtual method" );
	CUtlBuffer state;
	sq->WriteState( &state );
	CHECK( state.IsValid() && state.TellPut() > 0 );
	manager->DestroyVM( sq );
	sq = manager->CreateVM( SL_SQUIRREL );
	CHECK( sq && sq->RegisterClass( GetScriptDescForClass( Counter ) ) );
	sq->ReadState( &state );
	CHECK( state.IsValid() && state.TellGet() == state.TellPut() );
	CHECK( CallProbe( sq ) );
	manager->DestroyVM( sq );
	puts( "Squirrel restored the saved function in a fresh VM" );

	IScriptVM *lua = manager->CreateVM( SL_LUA );
	CHECK( lua );
	HSCRIPT chunk = lua->CompileScript( "function probe(n) return n*2 end", "smoke" );
	CHECK( chunk && chunk != INVALID_HSCRIPT );
	CHECK( lua->Run( chunk, NULL, true ) == SCRIPT_DONE );
	lua->ReleaseScript( chunk );
	CHECK( CallProbe( lua ) );
	manager->DestroyVM( lua );
	manager->Shutdown();
	manager->Disconnect();
	puts( "Lua compiled and called a function through its registry handle" );
}
