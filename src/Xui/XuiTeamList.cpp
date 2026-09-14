/*
XuiTeamList.cpp
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Tuesday February 05, 2008 3:31pm Stefan S.

*/

/* ---------- headers */

#include "stdafx.h"

#include "Xui\XuiTeamList.h"
#include "Xui\XuiPlayerDetailsScreen.h"
#include "Player\Team.h"

/* ---------- constants */

const long kTeamNameDataAssociation= 0;
const long kUserSelectableTeamCount= TeamId::MaxNumTeams-1; // exclude neutral

/* ---------- XuiTeamListBase */

XuiTeamListBase::XuiTeamListBase(
	void) :
		mOperateAsSpinner(false)
{
	return;
}

XuiTeamListBase::XuiTeamListBase(
	bool operateAsSpinner) :
		mOperateAsSpinner(operateAsSpinner)
{
	return;
}

XuiTeamListBase::~XuiTeamListBase(
	void)
{
	return;
}

HRESULT XuiTeamListBase::OnNotifyPress(
	HXUIOBJ hObj,
	BOOL &bHandled)
{
	// NOTE: use m_hObj, NOT hObj!
	long selectedItemIndex= XuiListGetCurSel(m_hObj, NULL);
	
	if (0<=selectedItemIndex && selectedItemIndex<kUserSelectableTeamCount)
	{
		// if we have a targetted player, operate on it
		// target comes from PlayerDetails UI first, lobby list second
		XuiPlayerDetailsScene *playerDetailsScene= GetActivePlayerDetailsScene();
		GameLobby &lobby= GameLobby::Get();
		LobbySlot *targetSlot= (playerDetailsScene!=NULL) ?
			playerDetailsScene->GetTargetLobbySlot() :
			lobby.FindSlot(lobby.GetSelectedIndex());
		TeamId team= TeamId::FromInt(selectedItemIndex);
		
		if (targetSlot!=NULL)
		{
			PlayerId pid= targetSlot->GetPlayer();
			Player *player= PlayerManager.FindPlayer(pid);
			
			// is there already a player in this slot?
			if (player!=NULL && (player->IsAi() || player->IsHuman()))
			{
				Router.RequestTeamChange(pid, team);
			}
		}
	}
	
	return S_OK;
}

HRESULT XuiTeamListBase::OnGetItemCountAll(
	XUIMessageGetItemCount *pGetItemCountData,
	BOOL &bHandled)
{
	pGetItemCountData->cItems= kUserSelectableTeamCount;
	bHandled= TRUE;
	
	return S_OK;
}

HRESULT XuiTeamListBase::OnGetSourceDataText(
	XUIMessageGetSourceText *pGetSourceTextData,
	BOOL &bHandled)
{
	if (pGetSourceTextData->iData==kTeamNameDataAssociation)
	{
		long index= pGetSourceTextData->iItem;
		
		if (0<=index && index<kUserSelectableTeamCount)
		{
			TeamId team= TeamId::FromInt(index);
			Team::TeamInfo *teamInfo= Team::GetTeamInfo(team);
			
			if (teamInfo!=NULL)
			{
				pGetSourceTextData->szText= teamInfo->m_name.c_str();
				bHandled= TRUE;
			}
		}
	}
	
	return S_OK;
}

HRESULT XuiTeamListBase::OnGetSourceDataImage(
	XUIMessageGetSourceImage *pGetSourceImageData,
	BOOL &bHandled)
{
	pGetSourceImageData->szPath= NULL;
	bHandled= TRUE;
	
	return S_OK;
}

HRESULT XuiTeamListBase::OnSelectChanged(
	HXUIOBJ hObjSource,
	XUINotifySelChanged *pData,
	BOOL &bHandled)
{
	//###stefan $NOTE Colm's hacky design - spinner acts as a slider control
	if (mOperateAsSpinner)
	{
		if (pData->iOldItem>=0 && // will be -1 on initialization
			pData->iItem!=pData->iOldItem)
		{
			OnNotifyPress(hObjSource, bHandled);
			bHandled= TRUE;
		}
	}
	
	return S_OK;
}

//static
void XuiTeamListBase::RegisterControls(
	void)
{
	HRESULT hr;
	
	hr= XuiTeamList::Register();	
	ASSERT(SUCCEEDED(hr));
	
	return;
}

/* ---------- XuiTeamList */

XuiTeamList::XuiTeamList() :
	XuiTeamListBase(true)
{
	return;
}
