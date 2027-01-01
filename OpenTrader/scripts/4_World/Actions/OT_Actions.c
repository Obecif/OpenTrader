modded class ActionConstructor
{
	override void RegisterActions(TTypenameArray actions)
	{
		super.RegisterActions(actions);
		actions.Insert(OT_ActionOpenTrade);
		actions.Insert(OT_ActionLockVehicle);
		actions.Insert(OT_ActionUnlockVehicle);
		actions.Insert(OT_ActionLockVehicleInside);
		actions.Insert(OT_ActionUnlockVehicleInside);
	}
}

class OT_ActionOpenTrade: ActionInteractBase
{
	protected int m_OT_MarkerIndex = -1;
	protected int m_OT_TraderId = -1;

	void OT_ActionOpenTrade()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ALL;
		m_Text = "#STR_OT_TRADE";
	}

	override void CreateConditionComponents()
	{
		m_ConditionTarget = new CCTObject(10.0);
		m_ConditionItem = new CCINone;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		m_OT_MarkerIndex = -1;
		m_OT_TraderId = -1;

		if (!player || !target || !target.GetObject())
			return false;
		if (player.IsInVehicle() || player.IsRestrained() || player.IsUnconscious())
			return false;

		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return false;
		OT_CatalogStore catalog = game.OT_GetCatalog();
		if (!catalog || !catalog.Markers || catalog.Markers.Count() == 0)
			return false;

		Object targetObj = target.GetObject();
		int resolvedIdx = -1;

		PlayerBase npc = PlayerBase.Cast(targetObj);
		if (npc && npc.OT_GetMarkerIndex() >= 0)
			resolvedIdx = npc.OT_GetMarkerIndex();

		if (resolvedIdx < 0)
		{
			BuildingBase bld = BuildingBase.Cast(targetObj);
			if (bld && bld.OT_GetMarkerIndex() >= 0)
				resolvedIdx = bld.OT_GetMarkerIndex();
		}

		if (resolvedIdx < 0 && catalog.IsDummyClass(targetObj.GetType()))
		{
			float maxDist = Math.Clamp(catalog.Vars.TradingDistance, 1.0, 10.0) + 1.0;
			resolvedIdx = OT_FindNearestMarker(player.GetPosition(), maxDist, catalog);
		}

		if (resolvedIdx < 0)
			return false;

		OT_MarkerDef marker = catalog.GetMarkerByIndex(resolvedIdx);
		if (!marker)
			return false;

		float allowedDist = Math.Clamp(catalog.Vars.TradingDistance, 1.0, 10.0) + 0.8;
		if (vector.Distance(player.GetPosition(), marker.Position) > allowedDist)
			return false;

		m_OT_MarkerIndex = resolvedIdx;
		m_OT_TraderId = marker.TraderId;

		OT_TraderDef td = catalog.GetTraderById(m_OT_TraderId);
		string baseLabel = Widget.TranslateString("#STR_OT_TRADE");
		if (td && td.Name != "")
			m_Text = baseLabel + " [" + OT_TraderMenu.LocalizeConfigLabel(td.Name) + "]";
		else
			m_Text = baseLabel;

		return true;
	}

	protected int OT_FindNearestMarker(vector pos, float maxDist, OT_CatalogStore catalog)
	{
		int bestIdx = -1;
		float bestSq = maxDist * maxDist;
		for (int i = 0; i < catalog.Markers.Count(); i++)
		{
			OT_MarkerDef m = catalog.Markers.Get(i);
			if (!m)
				continue;
			float dSq = vector.DistanceSq(pos, m.Position);
			if (dSq <= bestSq)
			{
				bestSq = dSq;
				bestIdx = i;
			}
		}
		return bestIdx;
	}

	protected void OT_OpenMenu(ActionData action_data)
	{
		if (!action_data || !action_data.m_Player)
			return;

		PlayerBase player = action_data.m_Player;
		if (!player.OT_IsSynced())
		{
			OT_NotificationManager.GetInstance().AddMessage("#STR_OT_SYNC_PENDING", 4.0);
			return;
		}
		if (GetGame().GetUIManager().GetMenu() != null)
			return;

		if (m_OT_MarkerIndex < 0)
			return;

		OT_TraderMenu menu = OT_TraderMenu.Cast(GetGame().GetUIManager().EnterScriptedMenu(OT_Const.MENU_ID, null));
		if (menu)
		{
			menu.OT_Setup(m_OT_MarkerIndex, m_OT_TraderId);
			player.m_OT_ActiveMenu = menu;
		}
	}

	override void OnExecuteClient(ActionData action_data)
	{
		OT_OpenMenu(action_data);
	}

	override void OnExecuteServer(ActionData action_data)
	{
		if (!GetGame().IsDedicatedServer() && action_data && action_data.m_Player == GetGame().GetPlayer())
			OT_OpenMenu(action_data);
	}
}

class OT_ActionLockVehicleCB: ActionContinuousBaseCB
{
	override void CreateActionComponent()
	{
		m_ActionData.m_ActionComponent = new CAContinuousTime(1.5);
	}
}

class OT_ActionLockVehicle: ActionContinuousBase
{
	void OT_ActionLockVehicle()
	{
		m_CallbackClass = OT_ActionLockVehicleCB;
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONFB_INTERACT;
		m_FullBody = true;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
		m_Text = "#STR_OT_LOCK_VEHICLE";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone;
		m_ConditionTarget = new CCTNonRuined(UAMaxDistances.DEFAULT);
	}

	protected CarScript OT_ResolveCar(ActionTarget target)
	{
		if (!target)
			return null;
		CarScript car = CarScript.Cast(target.GetObject());
		if (!car)
			car = CarScript.Cast(target.GetParent());
		return car;
	}

	protected bool OT_CanToggle(PlayerBase player, CarScript car, ItemBase item)
	{
		if (!player || !car)
			return false;
		if (player.OT_IsAdmin())
			return true;
		OT_VehicleKeyBase key = OT_VehicleKeyBase.Cast(item);
		if (key && !key.IsRuined() && key.OT_GetKeyHash() != 0 && key.OT_GetKeyHash() == car.m_OT_KeyHash)
			return true;
		return false;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!player || player.IsInVehicle())
			return false;
		CarScript car = OT_ResolveCar(target);
		if (!car || car.m_OT_Locked)
			return false;
		return OT_CanToggle(player, car, item);
	}

	override void OnFinishProgressServer(ActionData action_data)
	{
		if (!action_data || !action_data.m_Player)
			return;
		CarScript car = OT_ResolveCar(action_data.m_Target);
		if (!car || car.m_OT_Locked)
			return;
		if (!OT_CanToggle(action_data.m_Player, car, action_data.m_MainItem))
			return;

		car.m_OT_Locked = true;
		car.OT_CloseAllDoors();
		car.OT_SyncLockState();
		OT_NetworkSync.SendNotification(action_data.m_Player, "#STR_OT_VEHICLE_LOCKED", 3.5);
	}
}

class OT_ActionUnlockVehicle: ActionContinuousBase
{
	void OT_ActionUnlockVehicle()
	{
		m_CallbackClass = OT_ActionLockVehicleCB;
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONFB_INTERACT;
		m_FullBody = true;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
		m_Text = "#STR_OT_UNLOCK_VEHICLE";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone;
		m_ConditionTarget = new CCTNonRuined(UAMaxDistances.DEFAULT);
	}

	protected CarScript OT_ResolveCar(ActionTarget target)
	{
		if (!target)
			return null;
		CarScript car = CarScript.Cast(target.GetObject());
		if (!car)
			car = CarScript.Cast(target.GetParent());
		return car;
	}

	protected bool OT_CanToggle(PlayerBase player, CarScript car, ItemBase item)
	{
		if (!player || !car)
			return false;
		if (player.OT_IsAdmin())
			return true;
		OT_VehicleKeyBase key = OT_VehicleKeyBase.Cast(item);
		if (key && !key.IsRuined() && key.OT_GetKeyHash() != 0 && key.OT_GetKeyHash() == car.m_OT_KeyHash)
			return true;
		return false;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!player || player.IsInVehicle())
			return false;
		CarScript car = OT_ResolveCar(target);
		if (!car || !car.m_OT_Locked)
			return false;
		return OT_CanToggle(player, car, item);
	}

	override void OnFinishProgressServer(ActionData action_data)
	{
		if (!action_data || !action_data.m_Player)
			return;
		CarScript car = OT_ResolveCar(action_data.m_Target);
		if (!car || !car.m_OT_Locked)
			return;
		if (!OT_CanToggle(action_data.m_Player, car, action_data.m_MainItem))
			return;

		car.m_OT_Locked = false;
		car.OT_SyncLockState();
		OT_NetworkSync.SendNotification(action_data.m_Player, "#STR_OT_VEHICLE_UNLOCKED", 3.5);
	}
}

class OT_ActionLockVehicleInside: ActionContinuousBase
{
	void OT_ActionLockVehicleInside()
	{
		m_CallbackClass = OT_ActionLockVehicleCB;
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_STARTENGINE;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ALL;
		m_Text = "#STR_OT_LOCK_VEHICLE";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone;
		m_ConditionTarget = new CCTNone;
	}

	override bool CanBeUsedInVehicle()
	{
		return true;
	}

	override bool HasTarget()
	{
		return false;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!player || !player.IsInVehicle())
			return false;
		HumanCommandVehicle vehCmd = player.GetCommand_Vehicle();
		if (!vehCmd)
			return false;
		CarScript car = CarScript.Cast(vehCmd.GetTransport());
		if (!car || car.m_OT_Locked || !car.m_OT_HasKey)
			return false;
		if (!player.OT_IsAdmin() && car.CrewMemberIndex(player) != DayZPlayerConstants.VEHICLESEAT_DRIVER)
			return false;
		return true;
	}

	override void OnFinishProgressServer(ActionData action_data)
	{
		if (!action_data || !action_data.m_Player || !action_data.m_Player.IsInVehicle())
			return;
		HumanCommandVehicle vehCmd = action_data.m_Player.GetCommand_Vehicle();
		if (!vehCmd)
			return;
		CarScript car = CarScript.Cast(vehCmd.GetTransport());
		if (!car || car.m_OT_Locked || !car.m_OT_HasKey)
			return;
		if (!action_data.m_Player.OT_IsAdmin() && car.CrewMemberIndex(action_data.m_Player) != DayZPlayerConstants.VEHICLESEAT_DRIVER)
			return;

		car.m_OT_Locked = true;
		car.OT_CloseAllDoors();
		car.OT_SyncLockState();
		OT_NetworkSync.SendNotification(action_data.m_Player, "#STR_OT_VEHICLE_LOCKED", 3.5);
	}
}

class OT_ActionUnlockVehicleInside: ActionContinuousBase
{
	void OT_ActionUnlockVehicleInside()
	{
		m_CallbackClass = OT_ActionLockVehicleCB;
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_STARTENGINE;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ALL;
		m_Text = "#STR_OT_UNLOCK_VEHICLE";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone;
		m_ConditionTarget = new CCTNone;
	}

	override bool CanBeUsedInVehicle()
	{
		return true;
	}

	override bool HasTarget()
	{
		return false;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!player || !player.IsInVehicle())
			return false;
		HumanCommandVehicle vehCmd = player.GetCommand_Vehicle();
		if (!vehCmd)
			return false;
		CarScript car = CarScript.Cast(vehCmd.GetTransport());
		if (!car || !car.m_OT_Locked || !car.m_OT_HasKey)
			return false;
		if (!player.OT_IsAdmin() && car.CrewMemberIndex(player) != DayZPlayerConstants.VEHICLESEAT_DRIVER)
			return false;
		return true;
	}

	override void OnFinishProgressServer(ActionData action_data)
	{
		if (!action_data || !action_data.m_Player || !action_data.m_Player.IsInVehicle())
			return;
		HumanCommandVehicle vehCmd = action_data.m_Player.GetCommand_Vehicle();
		if (!vehCmd)
			return;
		CarScript car = CarScript.Cast(vehCmd.GetTransport());
		if (!car || !car.m_OT_Locked || !car.m_OT_HasKey)
			return;
		if (!action_data.m_Player.OT_IsAdmin() && car.CrewMemberIndex(action_data.m_Player) != DayZPlayerConstants.VEHICLESEAT_DRIVER)
			return;

		car.m_OT_Locked = false;
		car.OT_SyncLockState();
		OT_NetworkSync.SendNotification(action_data.m_Player, "#STR_OT_VEHICLE_UNLOCKED", 3.5);
	}
}

// Vanilla action lock guards
modded class ActionDetach
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!target || !target.GetObject())
			return false;
		CarScript car = CarScript.Cast(target.GetParent());
		if (car && car.OT_IsLocked())
			return false;
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionGetInTransport
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!target || !target.GetObject())
			return false;
		CarScript car = CarScript.Cast(target.GetObject());
		if (car && car.OT_IsLocked())
			return false;
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionCarDoorsOutside
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!target)
			return false;
		CarScript car = CarScript.Cast(target.GetParent());
		if (car && car.OT_IsLocked())
			return false;
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionCarDoors
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (player && player.GetCommand_Vehicle())
		{
			CarScript car = CarScript.Cast(player.GetCommand_Vehicle().GetTransport());
			if (car && car.OT_IsLocked())
				return false;
		}
		return super.ActionCondition(player, target, item);
	}
}

// Block all non-trader targeted actions (check pulse, feed, restrain, bandage, etc.) on Trader NPCs
modded class ActionBase
{
	override bool Can(PlayerBase player, ActionTarget target, ItemBase item, int condition_mask)
	{
		if (HasTarget() && target && !IsInherited(OT_ActionOpenTrade))
		{
			PlayerBase targetNpc = PlayerBase.Cast(target.GetObject());
			if (!targetNpc)
				targetNpc = PlayerBase.Cast(target.GetParent());
			if (targetNpc && targetNpc.OT_IsTraderNPC())
				return false;
		}
		return super.Can(player, target, item, condition_mask);
	}
}
