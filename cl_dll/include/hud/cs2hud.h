/*
cs2hud.h - HUD kieu CS2 (mod)

cvar:
  hud_cs2             1 = bat HUD kieu CS2
  hud_cs2_scale       co chu chung (mac dinh 1.25 cho dien thoai)
  hud_cs2_wpn         1 = hien cot vu khi ben phai
  hud_cs2_wpn_scale   co cua cot vu khi
  hud_cs2_wpn_x/y     dich cot vu khi (pixel, x duong = sang trai, y duong = len tren); mac dinh trung hang nut w1..w5
*/
#pragma once
#ifndef CS2HUD_H
#define CS2HUD_H

class CHudCS2 : public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	int Draw( float flTime );
	void Reset( void );

	bool Enabled( void ) const;

	enum
	{
		ICON_HEALTH = 0,
		ICON_ARMOR,
		ICON_ARMOR_HELMET,
		ICON_BULLET,
		ICON_EMBLEM_CT,
		ICON_EMBLEM_T,
		ICON_SKULL,
		ICON_PERSON,
		ICON_COUNT
	};

	// mau theo doi
	struct teamcolor_t { int r, g, b; };
	static teamcolor_t TeamAccent( int team );
	int LocalTeam( void ) const;

	// goi tu death.cpp
	void AddRoundKill( void ) { m_iRoundKills++; }

	// tien ich ve - toa do tinh bang pixel that cua man hinh
	float Unit( void ) const { return m_flUnit; }
	float TextWidth( float height, const char *str ) const;
	float DrawText( float x, float y, float height, const char *str, int r, int g, int b );
	float DrawTextShadow( float x, float y, float height, const char *str, int r, int g, int b );
	void DrawIcon( int icon, float x, float y, float size, int r, int g, int b );
	float DrawSprite( HSPRITE spr, const wrect_t &rc, float x, float y, float h, int r, int g, int b, bool measureOnly = false );
	void FillRect( float x, float y, float w, float h, int r, int g, int b, int a );
	void FillLineFade( float xStart, float y, float len, float h, int r, int g, int b, int a, bool toLeft );
	void Outline( float x, float y, float w, float h, float t, int r, int g, int b, int a );

private:
	void DrawBottomCenter( void );
	void DrawMoney( float flTime );
	void DrawTopBar( void );
	void DrawWeaponColumn( void );
	void BeginTextured( int texture );

	cvar_t *m_pEnable;
	cvar_t *m_pScale;
	cvar_t *m_pWpn, *m_pWpnScale, *m_pWpnX, *m_pWpnY;
	int m_iFontTex;
	int m_iIconTex;
	float m_flUnit; // 1 don vi thiet ke (man 1080p) tinh ra pixel that

	int m_iRoundKills;
	int m_iLastMoney;
	int m_iMoneyDelta;
	float m_flMoneyDeltaTime;
};

#endif // CS2HUD_H
