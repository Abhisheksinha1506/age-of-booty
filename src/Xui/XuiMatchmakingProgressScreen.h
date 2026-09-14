#pragma once
#ifndef __XUI_MATCHMAKING_PROGRESS_SCREEN_H__
#define __XUI_MATCHMAKING_PROGRESS_SCREEN_H__

#if 0 // obsoleted - made this a child scene in the lobby since overlaying screens is a nightmare

/*
XuiMatchmakingProgressScreen.h
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Thursday February 14, 2008 11:22am Stefan S.

<3
*/

/* ---------- headers */

#include "Xui\CustomXuiClass.h"

/* ---------- constants */

#define kMatchmakingProgressScreenResourceName		"MatchmakingProgressScreen.xur"

/* ---------- structures */

class XuiMatchmakingProgressScene : public CustomXuiClass
{
	// data
	private:
		HXUIOBJ mSceneObject;
		
	// member functions
	public:
		XuiMatchmakingProgressScene(void);
		virtual ~XuiMatchmakingProgressScene(void);

		void OnUpdate(void);
		
		static bool Active(void);

	protected:
		virtual bool HandleInit(HXUIOBJ hObj);
		virtual void HandleDestroy(HXUIOBJ hObj);
		virtual bool HandleKeyDown(BYTE userIndex, DWORD keyCode);
		
		BaseFunctor0 UpdateFunctor()
		{
			return Functor<XuiMatchmakingProgressScene>(this, &XuiMatchmakingProgressScene::OnUpdate);
		}
};

#endif // obsolete

#endif //__XUI_MATCHMAKING_PROGRESS_SCREEN_H__
