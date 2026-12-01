// Window test for the arm64 port: opens an SDL window through appframework's
// SDL manager, creates a Direct3D 9 device through togl, clears and presents
// a few frames, and reads a pixel back to check the clear reached the GPU.
// Not part of the game; built by devtools/port_smoke/run_wintest.sh.
#include "togl/rendermechanism.h"
#include "appframework/ilaunchermgr.h"
#include "tier0/dbg.h"
#include "tier0/icommandline.h"
#include "tier1/interface.h"
#include "tier1/strtools.h"
#include "vstdlib/cvar.h"
#include <stdio.h>
#include <unistd.h>

void *CreateSDLMgr(); // appframework/sdlmgr.cpp

// Hands out the SDL manager; everything else (cvar etc.) comes from vstdlib.
static void *TestFactory( const char *pName, int *pReturnCode )
{
	if ( !V_stricmp( pName, SDLMGR_INTERFACE_VERSION ) )
	{
		if ( pReturnCode )
			*pReturnCode = IFACE_OK;
		return CreateSDLMgr();
	}
	return VStdLib_GetICVarFactory()( pName, pReturnCode );
}

static int g_nFailures = 0;
#define CHECK( cond ) do { if ( cond ) { printf( "  ok    %s\n", #cond ); } else { printf( "  FAIL  %s\n", #cond ); ++g_nFailures; } fflush( stdout ); } while ( 0 )

int main( int argc, char **argv )
{
	setvbuf( stdout, NULL, _IONBF, 0 );
	CommandLine()->CreateCmdLine( argc, argv );

	const int nWidth = 960, nHeight = 540;

	printf( "window manager\n" );
	ILauncherMgr *pMgr = (ILauncherMgr *)CreateSDLMgr();
	CHECK( pMgr != NULL );
	CHECK( pMgr->Connect( TestFactory ) );
	CHECK( pMgr->Init() == INIT_OK );
	CHECK( pMgr->CreateGameWindow( "arm64 port: togl window test", true, nWidth, nHeight ) );

	// The GL error flag is sticky. Read (and so clear) it at each stage so an error is attributed to the stage that raised it.
	GLenum nErrWindow = glGetError();
	printf( "  GL error state after window setup: 0x%04x\n", nErrWindow );

	printf( "direct3d layer\n" );
	ToGLConnectLibraries( TestFactory );
	IDirect3D9 *pD3D = Direct3DCreate9( D3D_SDK_VERSION );
	CHECK( pD3D != NULL );

	D3DPRESENT_PARAMETERS pp;
	memset( &pp, 0, sizeof( pp ) );
	pp.BackBufferWidth = nWidth;
	pp.BackBufferHeight = nHeight;
	pp.BackBufferFormat = D3DFMT_A8R8G8B8;
	pp.BackBufferCount = 1;
	pp.MultiSampleType = D3DMULTISAMPLE_NONE;
	pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	pp.Windowed = TRUE;
	pp.EnableAutoDepthStencil = TRUE;
	pp.AutoDepthStencilFormat = D3DFMT_D24S8;

	IDirect3DDevice9 *pDevice = NULL;
	HRESULT hr = pD3D->CreateDevice( 0, D3DDEVTYPE_HAL, NULL, D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &pDevice );
	CHECK( hr == S_OK && pDevice != NULL );
	if ( !pDevice )
	{
		printf( "WINDOW TEST FAILED (no device)\n" );
		return 1;
	}

	printf( "renderer: %s / %s\n", (const char *)gGL->glGetString( GL_RENDERER ), (const char *)gGL->glGetString( GL_VERSION ) );
	GLenum nErrDevice = glGetError();
	printf( "  GL error state after device creation: 0x%04x\n", nErrDevice );
	CHECK( nErrDevice == GL_NO_ERROR );

	printf( "frames\n" );
	// Three solid colours, about a second each, so the window is visibly changing.
	static const unsigned char rgColors[3][3] = { { 200, 40, 40 }, { 40, 200, 40 }, { 40, 40, 200 } };
	int nGoodReadbacks = 0, nFrames = 0;
	for ( int iColor = 0; iColor < 3; ++iColor )
	{
		for ( int i = 0; i < 60; ++i, ++nFrames )
		{
			pMgr->PumpWindowsMessageLoop();
			pDevice->BeginScene();
			pDevice->Clear( 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
				D3DCOLOR_XRGB( rgColors[iColor][0], rgColors[iColor][1], rgColors[iColor][2] ), 1.0f, 0 );

			if ( i == 30 )
			{
				// Read one pixel back from whatever framebuffer the clear just drew into.
				GLint nDrawFBO = 0;
				gGL->glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING_EXT, &nDrawFBO );
				gGL->glBindFramebufferEXT( GL_READ_FRAMEBUFFER_EXT, nDrawFBO );
				unsigned char px[4] = { 0, 0, 0, 0 };
				glReadPixels( nWidth / 2, nHeight / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px );
				bool bMatch = abs( px[0] - rgColors[iColor][0] ) <= 2 && abs( px[1] - rgColors[iColor][1] ) <= 2 && abs( px[2] - rgColors[iColor][2] ) <= 2;
				printf( "  colour %d: cleared to (%d %d %d), read back (%d %d %d) from framebuffer %d  %s\n", iColor,
					rgColors[iColor][0], rgColors[iColor][1], rgColors[iColor][2], px[0], px[1], px[2], nDrawFBO, bMatch ? "match" : "MISMATCH" );
				if ( bMatch )
					++nGoodReadbacks;
			}

			pDevice->EndScene();
			pDevice->Present( NULL, NULL, NULL, NULL );
		}
	}
	GLenum nErr = gGL->glGetError();
	printf( "  presented %d frames, GL error state 0x%04x\n", nFrames, nErr );
	CHECK( nGoodReadbacks == 3 );
	CHECK( nErr == GL_NO_ERROR );

	printf( "%s (%d failure%s)\n", g_nFailures ? "WINDOW TEST FAILED" : "WINDOW TEST PASSED", g_nFailures, g_nFailures == 1 ? "" : "s" );
	return g_nFailures ? 1 : 0;
}
