#pragma once

#include "CustomXuiClass.h"

//-----------------------------------------------------------------------------

class XuiDebugAiStats : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiDebugAiStats();
	virtual ~XuiDebugAiStats();

	static XuiDebugAiStats* GetSingletonPtr();

	bool ToggleDisplayAiDebug();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual HRESULT DestroyInstance();
	virtual bool HandleInit( HXUIOBJ hObj );

	BaseFunctor0 UpdateFunctor()
	{
		return Functor<XuiDebugAiStats>(this,&XuiDebugAiStats::OnUpdate);
	}

	void __fastcall OnUpdate();

private: // Private member functions ------------------------------------------

	void InitializeMembers();

	void RefreshDisplay( PlayerId player_id );

private:

	static XuiDebugAiStats* m_Instance;

	bool m_DisplayAiDebug;
};
