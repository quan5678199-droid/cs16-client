/*
inspect.cpp -- CS2-style weapon inspect for cs16-client.

Console command "inspect" (bind it to a key / touch button):
plays the first matching "inspect" sequence found in the current
v_ model. Works with any v_*.mdl that has sequences named like
"inspect", "inspect_unsil", "inspect_1", "inspect_2" ...

The animation is played locally only (client-side). Any real weapon
animation (shoot, reload, draw, idle) sent by the weapon code replaces
it automatically, just like in CS2.
*/

#include <string.h>
#if _WIN32
#define strncasecmp _strnicmp
#endif

#include "hud.h"
#include "cl_util.h"
#include "com_weapons.h"
#include "studio.h"
#include "r_studioint.h"

extern engine_studio_api_t IEngineStudio;

static cvar_t *cl_inspect_enable;

static bool StrStartsWithI( const char *s, const char *prefix )
{
	return strncasecmp( s, prefix, strlen( prefix ) ) == 0;
}

static bool StrHasI( const char *s, const char *needle )
{
	size_t n = strlen( needle );
	for( ; *s; s++ )
	{
		if( strncasecmp( s, needle, n ) == 0 )
			return true;
	}
	return false;
}

static void Inspect_f( void )
{
	if( cl_inspect_enable && cl_inspect_enable->value == 0.0f )
		return;

	// dead, spectating, intermission or scoped: do nothing
	if( g_iUser1 || gHUD.m_iIntermission )
		return;
	if( gHUD.m_iFOV && gHUD.m_iFOV < 90 )
		return;

	cl_entity_t *view = gEngfuncs.GetViewModel();
	if( !view || !view->model )
		return;

	studiohdr_t *hdr = (studiohdr_t *)IEngineStudio.Mod_Extradata( view->model );
	if( !hdr || hdr->numseq <= 0 )
		return;

	mstudioseqdesc_t *seqs = (mstudioseqdesc_t *)( (byte *)hdr + hdr->seqindex );

	// Already inspecting? Don't restart the animation.
	int cur = view->curstate.sequence;
	if( cur >= 0 && cur < hdr->numseq && StrStartsWithI( seqs[cur].label, "inspect" ) )
		return;

	// Silencer state: the current sequence name tells us (e.g. "idle_unsil").
	bool unsil = cur >= 0 && cur < hdr->numseq && StrHasI( seqs[cur].label, "unsil" );

	int candidates[16];
	int count = 0;

	for( int i = 0; i < hdr->numseq && count < 16; i++ )
	{
		const char *label = seqs[i].label;
		if( !StrStartsWithI( label, "inspect" ) )
			continue;
		if( StrHasI( label, "unsil" ) != unsil )
			continue;
		candidates[count++] = i;
	}

	// model has no "_unsil" variant: fall back to any inspect sequence
	if( count == 0 )
	{
		for( int i = 0; i < hdr->numseq && count < 16; i++ )
		{
			if( StrStartsWithI( seqs[i].label, "inspect" ) )
				candidates[count++] = i;
		}
	}

	if( count == 0 )
		return; // this weapon model has no inspect animation

	int pick = candidates[count > 1 ? Com_RandomLong( 0, count - 1 ) : 0];

	// Play locally without touching the predicted anim state, so the
	// next real weapon animation still overrides it.
	gEngfuncs.pfnWeaponAnim( pick, view->curstate.body );
}

void Inspect_Init( void )
{
	cl_inspect_enable = CVAR_CREATE( "cl_inspect_enable", "1", FCVAR_ARCHIVE );
	gEngfuncs.pfnAddCommand( "inspect", Inspect_f );
}
