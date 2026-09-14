#pragma once

#include "CustomXuiClass.h"

#include "UI\StringTable.h"

//-----------------------------------------------------------------------------

class DescriptionPage : public CustomXuiClass
{
public:

	DescriptionPage( LPCWSTR className, LPCWSTR baseClass );

protected:

	virtual bool HandleInit( HXUIOBJ hObj );

	// Called when child xui objects gain focus
	virtual bool HandleSetFocus( HXUIOBJ hObj );

protected:

	XuiStateObject m_descriptionText;
	XuiObjectDescriptionMap m_descriptions;
};

//-----------------------------------------------------------------------------

class XuiGameOptionPage : public DescriptionPage
{
public:

	XuiGameOptionPage();
	virtual ~XuiGameOptionPage();

};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

class XuiGameOptions : public DescriptionPage
{
public: // Public member functions --------------------------------------------

	XuiGameOptions();
	virtual ~XuiGameOptions();

	static void RegisterControls();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );

	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	void __fastcall HandleDialog( XuiDialogReturnStruct &retVal );
	XuiDialogCallback HandleDialogFunctor();


private: // Private member functions ------------------------------------------
	void InitializeMembers();

private: // Private member variables ------------------------------------------
	HXUIOBJ m_root;

	XuiStateObject m_GameRules;
	XuiStateObject m_Upgrades;
	XuiStateObject m_Resources;
	XuiStateObject m_Curses;
	XuiStateObject m_LobbyPrivacy;	
	XuiStateObject m_doneButton;
	XuiStateObject m_defaultSettings;

	MapId m_curMap;

	GameSettings m_gameSettingsAtCreation;
};
