class OT_BanknoteBase: Inventory_Base
{
}

class OT_Banknote_1: OT_BanknoteBase
{
}

class OT_Banknote_5: OT_BanknoteBase
{
}

class OT_Banknote_10: OT_BanknoteBase
{
}

class OT_Banknote_25: OT_BanknoteBase
{
}

class OT_Banknote_50: OT_BanknoteBase
{
}

class OT_Banknote_100: OT_BanknoteBase
{
}

class OT_Wallet: Container_Base
{
	override bool CanReceiveItemIntoCargo(EntityAI item)
	{
		if (!super.CanReceiveItemIntoCargo(item))
			return false;
		if (!item)
			return false;
		if (item.IsKindOf("OT_BanknoteBase") || item.IsKindOf("OT_VehicleKeyBase") || item.IsKindOf("Paper"))
			return true;
		DayZGame game = DayZGame.Cast(GetGame());
		if (game && game.OT_GetCatalog() && game.OT_GetCatalog().IsCurrencyClass(item.GetType()))
			return true;
		return false;
	}
}

class OT_VehicleKeyBase: Inventory_Base
{
	protected int m_OT_KeyHash;

	void OT_VehicleKeyBase()
	{
		m_OT_KeyHash = 0;
		RegisterNetSyncVariableInt("m_OT_KeyHash");
	}

	int OT_GetKeyHash()
	{
		return m_OT_KeyHash;
	}

	void OT_SetKeyHash(int hash)
	{
		m_OT_KeyHash = hash;
		SetSynchDirty();
	}

	override void OnStoreSave(ParamsWriteContext ctx)
	{
		super.OnStoreSave(ctx);
		ctx.Write(OT_Const.KEY_PERSIST_MAGIC);
		ctx.Write(m_OT_KeyHash);
	}

	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;

		int magic = 0;
		if (!ctx.Read(magic) || magic != OT_Const.KEY_PERSIST_MAGIC)
			return true;

		int savedHash = 0;
		if (ctx.Read(savedHash))
			m_OT_KeyHash = savedHash;

		return true;
	}

	override string GetTooltip()
	{
		string baseTip = super.GetTooltip();
		if (baseTip.Length() > 1 && baseTip.Substring(0, 1) == "#")
			baseTip = Widget.TranslateString(baseTip);
		if (m_OT_KeyHash > 0)
		{
			int shortCode = m_OT_KeyHash % 10000;
			return baseTip + " | " + Widget.TranslateString("#STR_OT_KEY_PAIRED") + " #" + shortCode.ToStringLen(4);
		}
		return baseTip + " | " + Widget.TranslateString("#STR_OT_KEY_BLANK");
	}

	override void SetActions()
	{
		super.SetActions();
		AddAction(OT_ActionLockVehicle);
		AddAction(OT_ActionUnlockVehicle);
	}
}

class OT_VehicleKey: OT_VehicleKeyBase
{
}

class OT_VehicleKey_Red: OT_VehicleKeyBase
{
}

class OT_VehicleKey_Blue: OT_VehicleKeyBase
{
}

class OT_VehicleKey_Green: OT_VehicleKeyBase
{
}

class OT_VehicleKey_Yellow: OT_VehicleKeyBase
{
}

class OT_VehicleKey_White: OT_VehicleKeyBase
{
}

class OT_RoadCone: House
{
}
