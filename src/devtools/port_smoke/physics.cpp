#include "mathlib/mathlib.h"
#include "vphysics_interface.h"
#include "cmodel.h"
#include "vcollide_parse.h"
#include "vphysics/collision_set.h"
#include "gametrace.h"
#include "tier0/icommandline.h"
#include "vstdlib/cvar.h"
#include <dlfcn.h>
#include <stdio.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #test); return 1; } } while (0)

int main( int argc, char **argv )
{
	setbuf( stdout, NULL );
	CommandLine()->CreateCmdLine( argc, argv );
	MathLib_Init( 2.2f, 2.2f, 0, 2 );
	void *module = dlopen( "../game/bin/vphysics.dylib", RTLD_NOW );
	if ( !module )
		fprintf( stderr, "%s\n", dlerror() );
	CHECK( module );
	CreateInterfaceFn factory = (CreateInterfaceFn)dlsym( module, "CreateInterface" );
	CHECK( factory );
	IPhysics *physics = (IPhysics *)factory( VPHYSICS_INTERFACE_VERSION, NULL );
	IPhysicsCollision *collision = (IPhysicsCollision *)factory( VPHYSICS_COLLISION_INTERFACE_VERSION, NULL );
	IPhysicsSurfaceProps *surfaces = (IPhysicsSurfaceProps *)factory( VPHYSICS_SURFACEPROPS_INTERFACE_VERSION, NULL );
	CHECK( physics && collision && surfaces );
	CHECK( physics->Connect( VStdLib_GetICVarFactory() ) && physics->Init() == INIT_OK );
	surfaces->ParseSurfaceData( "smoke", "default { friction 0.8 density 1000 elasticity 0.1 }" );
	CHECK( surfaces->GetSurfaceIndex( "default" ) == 0 );
	IVPhysicsKeyParser *parser = collision->VPhysicsKeyParserCreate(
		"staticsolid { index 2 contents 65536 } "
		"collisionrules { collisionpair \"1,2\" } animatedfriction { animfrictionmax 12 animfrictiontimehold 2 }" );
	CHECK( parser );
	solid_t clip = {};
	parser->ParseSolid( &clip, NULL );
	CHECK( clip.index == 2 && clip.contents == CONTENTS_PLAYERCLIP );
	ragdollcollisionrules_t rules;
	rules.Defaults( physics, physics->FindOrCreateCollisionSet( 1, 3 ) );
	parser->ParseCollisionRules( &rules, NULL );
	CHECK( rules.pCollisionSet->ShouldCollide( 1, 2 ) );
	ragdollanimatedfriction_t friction;
	parser->ParseRagdollAnimatedFriction( &friction, NULL );
	CHECK( friction.maxFriction == 12 && friction.timeHold == 2 && parser->Finished() );
	collision->VPhysicsKeyParserDestroy( parser );
	physics->DestroyAllCollisionSets();

	Vector mins( -8, -8, -8 ), maxs( 8, 8, 8 );
	CPhysCollide *box = collision->BBoxToCollide( mins, maxs );
	CHECK( box && collision->CollideGetRadius( box ) > 8 );
	Ray_t ray;
	trace_t trace;
	Vector extent( 1, 1, 1 );
	ray.Init( Vector( -32, 0, 0 ), Vector( 32, 0, 0 ), -extent, extent );
	CHECK( collision->TraceBoxAA( ray, box, &trace ) );
	CHECK( trace.DidHit() && trace.fraction > 0.3f && trace.fraction < 0.4f );
	printf( "Box hit at fraction %.4f\n", trace.fraction );
	ray.Init( Vector( -32, 32, 0 ), Vector( 32, 32, 0 ), -extent, extent );
	CHECK( collision->TraceBoxAA( ray, box, &trace ) && !trace.DidHit() && trace.fraction == 1 );

	IPhysicsEnvironment *env = physics->CreateEnvironment();
	CHECK( env );
	const float dt = 1.0f / 60.0f;
	env->SetSimulationTimestep( dt );
	env->SetGravity( Vector( 0, 0, -600 ) );
	env->SetAlternateGravity( Vector( 0, 0, -120 ) );
	Vector alternate;
	env->GetAlternateGravity( &alternate );
	CHECK( fabs( alternate.z + 120 ) < 0.01f );
	objectparams_t params = {};
	params.mass = params.inertia = params.volume = 1;
	params.pName = "smoke";
	IPhysicsObject *normal = env->CreateSphereObject( 2, 0, Vector( 0, 0, 100 ), vec3_angle, &params, false );
	IPhysicsObject *ragdoll = env->CreateSphereObject( 2, 0, Vector( 32, 0, 100 ), vec3_angle, &params, false );
	CHECK( normal && ragdoll );
	ragdoll->SetCollisionHints( COLLISION_HINT_DEBRIS );
	CHECK( ragdoll->GetCollisionHints() == COLLISION_HINT_DEBRIS );
	ragdoll->SetSphereRadius( 3.0f );
	CHECK( fabs( ragdoll->GetSphereRadius() - 3.0f ) < 0.001f );
	ragdoll->SetUseAlternateGravity( true );
	normal->Wake();
	ragdoll->Wake();
	for ( int i = 0; i < 30; ++i )
		env->Simulate( dt );
	Vector normalVelocity, alternateVelocity;
	normal->GetVelocity( &normalVelocity, NULL );
	ragdoll->GetVelocity( &alternateVelocity, NULL );
	printf( "Vertical velocities after 30 ticks: %.2f and %.2f\n", normalVelocity.z, alternateVelocity.z );
	CHECK( normalVelocity.z < -270 && alternateVelocity.z < -54 );
	CHECK( fabs( normalVelocity.z - 5 * alternateVelocity.z ) < 0.1f );

	env->SetPredicted( true );
	env->SetPredictionCommandNum( 7 );
	env->Simulate( dt );
	Vector saved, restored;
	ragdoll->GetPosition( &saved, NULL );
	env->SetPredictionCommandNum( 8 );
	env->Simulate( dt );
	env->SetPredictionCommandNum( 7 );
	env->RestorePredictedSimulation();
	ragdoll->GetPosition( &restored, NULL );
	CHECK( (saved - restored).Length() < 0.01f );
	IPredictedPhysicsObject *predicted = ragdoll->GetPredictedInterface();
	CHECK( predicted );
	const Vector correction( 2, 0, 0 );
	predicted->SetErrorDelta_Position( correction );
	env->RestorePredictedSimulation();
	ragdoll->GetPosition( &restored, NULL );
	CHECK( (saved + correction - restored).Length() < 0.01f );
	env->DoneReferencingPreviousCommands( 7 );
	ragdoll->SetPosition( vec3_origin, vec3_angle, true );
	env->RestorePredictedSimulation();
	ragdoll->GetPosition( &restored, NULL );
	CHECK( (saved + correction - restored).Length() < 0.01f );
	physics->DestroyEnvironment( env );
	collision->DestroyCollide( box );
	physics->Shutdown();
	physics->Disconnect();
	puts( "Physics smoke test passed" );
}
