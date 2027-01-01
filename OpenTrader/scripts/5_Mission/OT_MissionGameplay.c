modded class MissionGameplay
{
	override void OnInit()
	{
		super.OnInit();
		OT_NotificationManager.GetInstance();
	}

	override UIScriptedMenu CreateScriptedMenu(int id)
	{
		UIScriptedMenu menu = super.CreateScriptedMenu(id);
		if (!menu && id == OT_Const.MENU_ID)
		{
			menu = new OT_TraderMenu();
			menu.SetID(OT_Const.MENU_ID);
		}
		return menu;
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		OT_NotificationManager.GetInstance().Update(timeslice);
	}

	override void OnKeyPress(int key)
	{
		if (key == KeyCode.KC_ESCAPE)
		{
			UIScriptedMenu active = GetGame().GetUIManager().GetMenu();
			if (active && active.GetID() == OT_Const.MENU_ID)
			{
				active.Close();
				return;
			}
		}
		super.OnKeyPress(key);
	}
}
