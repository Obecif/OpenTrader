modded class WeaponManager
{
	override bool CanFire(Weapon_Base wpn)
	{
		if (m_player && m_player.OT_IsInSafeZone())
			return false;
		return super.CanFire(wpn);
	}
}

modded class ActionUnpin
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (player && player.OT_IsInSafeZone())
			return false;
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionRestrainTarget
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (player && player.OT_IsInSafeZone())
			return false;
		if (target)
		{
			PlayerBase targetPlayer = PlayerBase.Cast(target.GetObject());
			if (targetPlayer && targetPlayer.OT_IsInSafeZone())
				return false;
		}
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionDeployObject
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (player && player.OT_IsInSafeZone())
			return false;
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionActivateTrap
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (player && player.OT_IsInSafeZone())
			return false;
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionTriggerRemotely
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (player && player.OT_IsInSafeZone())
			return false;
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionForceConsume
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (player && player.OT_IsInSafeZone())
			return false;
		if (target)
		{
			PlayerBase tp = PlayerBase.Cast(target.GetObject());
			if (tp && tp.OT_IsInSafeZone())
				return false;
		}
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionInjectTarget
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (player && player.OT_IsInSafeZone())
			return false;
		if (target)
		{
			PlayerBase tp = PlayerBase.Cast(target.GetObject());
			if (tp && tp.OT_IsInSafeZone())
				return false;
		}
		return super.ActionCondition(player, target, item);
	}
}

modded class ActionPushCar
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (player && player.OT_IsInSafeZone())
			return false;
		return super.ActionCondition(player, target, item);
	}
}

modded class DayZPlayerImplementThrowing
{
	protected DayZPlayer m_OT_Player;

	void DayZPlayerImplementThrowing(DayZPlayer pPlayer)
	{
		m_OT_Player = pPlayer;
	}

	override void HandleThrowing(HumanInputController pHic, HumanCommandWeapons pHcw, EntityAI pEntityInHands, float pDt)
	{
		PlayerBase pb = PlayerBase.Cast(m_OT_Player);
		if (pb && pb.OT_IsInSafeZone())
			return;
		super.HandleThrowing(pHic, pHcw, pEntityInHands, pDt);
	}
}
