// Smoke test for the arm64 foundation libraries (tier0, tier1, mathlib, vstdlib).
// Exercises the code paths changed by the port. Not part of the source tree.
#include "tier0/platform.h"
#include "tier0/dbg.h"
#include "tier0/fasttimer.h"
#include "tier0/threadtools.h"
#include "tier0/tslist.h"
#include "tier1/utlvector.h"
#include "tier1/utllinkedlist.h"
#include "tier1/utlbuffer.h"
#include "tier1/checksum_crc.h"
#include "tier1/bitbuf.h"
#include "tier1/commandbuffer.h"
#include "tier1/utlsymbollarge.h"
#include "tier1/strtools.h"
#include "mathlib/mathlib.h"
#include "mathlib/vector.h"
#include <stdio.h>
#include <math.h>
#include <unistd.h>

static int g_nFailures = 0;
#define CHECK( cond ) do { if ( cond ) { printf( "  ok    %s\n", #cond ); } else { printf( "  FAIL  %s\n", #cond ); ++g_nFailures; } } while ( 0 )

static int32 g_nThreadCounter = 0;
static uintp WorkerThread( void *pParam )
{
	*static_cast<bool *>( pParam ) = ThreadInMainThread();
	for ( int i = 0; i < 100000; ++i )
		ThreadInterlockedIncrement( &g_nThreadCounter );
	return 0;
}

int main()
{
	printf( "sizeof(void*)=%d sizeof(intp)=%d sizeof(long)=%d\n", (int)sizeof( void * ), (int)sizeof( intp ), (int)sizeof( long ) );
	CHECK( sizeof( intp ) == 8 );

	printf( "timers\n" );
	double t0 = Plat_FloatTime();
	CFastTimer timer;
	timer.Start();
	usleep( 50000 );
	timer.End();
	double t1 = Plat_FloatTime();
	double flWall = t1 - t0;
	double flFast = timer.GetDuration().GetSeconds();
	printf( "  wall %.4fs  fasttimer %.4fs\n", flWall, flFast );
	CHECK( flWall > 0.04 && flWall < 0.5 );
	CHECK( flFast > 0.04 && flFast < 0.5 );

	printf( "atomics\n" );
	int32 n32 = 5;
	CHECK( ThreadInterlockedExchange( &n32, 9 ) == 5 && n32 == 9 );
	int64 n64 = 0x100000000LL;
	CHECK( ThreadInterlockedExchangeAdd64( &n64, 7 ) == 0x100000000LL && n64 == 0x100000007LL );
	CHECK( ThreadInterlockedIncrement64( &n64 ) == 0x100000008LL );
	CHECK( ThreadInterlockedCompareExchange64( &n64, 1, 0x100000008LL ) == 0x100000008LL );
	int a = 1, b = 2;
	void *pv = &a;
	CHECK( ThreadInterlockedCompareExchangePointer( &pv, &b, &a ) == &a && pv == &b );

	int rgInts[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
	CInterlockedPtr<int> ip( &rgInts[2] );
	++ip;
	CHECK( (int *)ip == &rgInts[3] );
	ip += 3;
	CHECK( (int *)ip == &rgInts[6] );
	--ip;
	CHECK( (int *)ip == &rgInts[5] );
	CHECK( ip.AtomicAdd( -5 ) == &rgInts[5] && (int *)ip == &rgInts[0] );

	TSLNodeBase_t first = {}, second = {};
	CTSListBase pending;
	CHECK( pending.Push( &first ) == NULL );
	CHECK( pending.Push( &second ) == &first && pending.Count() == 2 );
	CHECK( pending.Pop() == &second && pending.Count() == 1 );
	CHECK( pending.Detach() == &first && pending.Count() == 0 );
	CHECK( pending.Pop() == NULL );

	printf( "threads\n" );
	CHECK( ThreadInMainThread() );
	bool workerIsMain[4] = {};
	ThreadHandle_t h[4];
	for ( int i = 0; i < 4; ++i )
		h[i] = CreateSimpleThread( WorkerThread, &workerIsMain[i] );
	for ( int i = 0; i < 4; ++i )
		{
		ThreadJoin( h[i] );
		CHECK( !workerIsMain[i] );
	}
	CHECK( g_nThreadCounter == 400000 );

	printf( "containers\n" );
	CUtlVector<int> vec;
	for ( int i = 0; i < 1000; ++i )
		vec.AddToTail( i * 3 );
	CHECK( vec.Count() == 1000 && vec[999] == 2997 );

	CUtlFixedLinkedList<int> list;
	int nSum = 0;
	for ( int i = 1; i <= 500; ++i )
		list.AddToTail( i );
	int nWalked = 0;
	for ( intp it = list.Head(); it != list.InvalidIndex(); it = list.Next( it ) )
	{
		nSum += list[it];
		++nWalked;
	}
	CHECK( nWalked == 500 && nSum == 125250 );
	list.Remove( list.Head() );
	CHECK( list.Count() == 499 && list[list.Head()] == 2 );

	char crcInput[16] = {};
	for ( int offset = 0; offset < 4; ++offset )
	{
		memcpy( crcInput + offset, "123456789", 9 );
		CHECK( CRC32_ProcessSingleBuffer( crcInput + offset, 9 ) == 0xcbf43926u );
	}

	// A 32-bit connectionless header is followed immediately by the command byte.
	uint32 packet[16] = {};
	bf_write packetWriter( packet, sizeof( packet ) );
	packetWriter.WriteLong( -1 );
	packetWriter.WriteByte( 'q' );
	packetWriter.WriteFloat( 1.25f );
	packetWriter.WriteLongLong( 0x1234567887654321LL );
	const byte payload[] = { 1, 2, 3, 4, 5, 6, 7, 8 };
	packetWriter.WriteBytes( payload, sizeof( payload ) );
	CHECK( packetWriter.GetNumBytesWritten() == 25 );
	CHECK( packet[0] == 0xffffffffu && reinterpret_cast<byte *>( packet )[4] == 'q' );
	bf_read packetReader( packet, packetWriter.GetNumBytesWritten() );
	CHECK( packetReader.ReadLong() == -1 && packetReader.ReadByte() == 'q' );
	CHECK( packetReader.ReadFloat() == 1.25f );
	CHECK( packetReader.ReadLongLong() == 0x1234567887654321LL );
	uint32 copied[4] = { 0, 0, 0xaabbccddu, 0 };
	CHECK( packetReader.ReadBytes( copied, sizeof( payload ) ) );
	CHECK( !memcmp( copied, payload, sizeof( payload ) ) && copied[2] == 0xaabbccddu );

	CUtlSymbolTableLargeMT symbols;
	CUtlSymbolLarge element = symbols.AddString( "DmElement" );
	CHECK( element.IsValid() && !V_strcmp( element.String(), "DmElement" ) );
	CHECK( symbols.AddString( "DmElement" ) == element );
	symbols.Commit();
	CHECK( symbols.Find( "DmElement" ) == element );
	CHECK( !symbols.Find( "missing" ).IsValid() );

	CCommandBuffer commands;
	commands.SetWaitEnabled( true );
	CHECK( commands.AddText( "first; wait 2; last" ) );
	commands.BeginProcessingCommands( 1 );
	CHECK( commands.DequeueNextCommand() && !V_strcmp( commands.ArgV()[0], "first" ) );
	CHECK( commands.AddText( "immediate" ) );
	CHECK( commands.DequeueNextCommand() && !V_strcmp( commands.ArgV()[0], "immediate" ) );
	CHECK( !commands.DequeueNextCommand() );
	commands.EndProcessingCommands();
	commands.BeginProcessingCommands( 2 );
	CHECK( commands.DequeueNextCommand() && !V_strcmp( commands.ArgV()[0], "last" ) );
	commands.EndProcessingCommands();

	CUtlBuffer buf;
	buf.PutInt( 0x12345678 );
	buf.PutString( "arm64" );
	char sz[16];
	int nRead = buf.GetInt();
	buf.GetString( sz, sizeof( sz ) );
	CHECK( nRead == 0x12345678 && !V_strcmp( sz, "arm64" ) );

	printf( "mathlib\n" );
	MathLib_Init( 2.2f, 2.2f, 0.0f, 2 );
	CHECK( RoundFloatToInt( 2.5f ) == 2 && RoundFloatToInt( 3.5f ) == 4 && RoundFloatToInt( -1.6f ) == -2 );
	CHECK( RoundFloatToByte( 200.4f ) == 200 );
	Vector v( 3.0f, 4.0f, 12.0f );
	float flLen = VectorNormalize( v );
	printf( "  len %.5f  v=(%.5f %.5f %.5f)\n", flLen, v.x, v.y, v.z );
	CHECK( fabsf( flLen - 13.0f ) < 0.001f );
	CHECK( fabsf( v.x - 3.0f / 13.0f ) < 0.001f && fabsf( v.z - 12.0f / 13.0f ) < 0.001f );
	CHECK( fabsf( FastCos( 1.0f ) - cosf( 1.0f ) ) < 0.001f );
	float s, c;
	SinCos( 0.5f, &s, &c );
	CHECK( fabsf( s - sinf( 0.5f ) ) < 0.0001f && fabsf( c - cosf( 0.5f ) ) < 0.0001f );
	CHECK( fabsf( FastSqrt( 49.0f ) - 7.0f ) < 0.001f );
	CHECK( fabsf( FastRSqrt( 4.0f ) - 0.5f ) < 0.01f );

	printf( "%s (%d failure%s)\n", g_nFailures ? "SMOKE TEST FAILED" : "SMOKE TEST PASSED", g_nFailures, g_nFailures == 1 ? "" : "s" );
	return g_nFailures ? 1 : 0;
}
