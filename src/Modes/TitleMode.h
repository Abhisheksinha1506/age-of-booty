#pragma once
#include "GameMode.h"

class TitleMode : public GameMode
{
public:

	TitleMode();
	virtual ~TitleMode();

	DEFINE_CLASS_ID(TitleMode)

	virtual void Begin();
	virtual void End();

	virtual void Update();
	virtual void DrawWorld();

    void LoadContent() //(ContentManager content)
    {
    }

private:

    enum PageId
    {
        None,
        Main,
        Multiplayer,
        ProfileList,
    };

    /// <summary>
    /// which page is being viewed
    /// </summary>
    PageId m_page;

	TeamId TeamIndex;
	HXUIOBJ m_titleMenu;

#if 0
        Menu m_menu = new Menu();


        Include m_interface = null;
#endif
};
