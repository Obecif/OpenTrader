modded class BuildingBase
{
	int m_OT_MarkerIndex;

	void BuildingBase()
	{
		m_OT_MarkerIndex = -1;
		RegisterNetSyncVariableInt("m_OT_MarkerIndex");
	}

	void OT_SetMarkerIndex(int idx)
	{
		m_OT_MarkerIndex = idx;
		SetSynchDirty();
	}

	int OT_GetMarkerIndex()
	{
		return m_OT_MarkerIndex;
	}
}

modded class BarrelHoles_ColorBase
{
	bool m_OT_IsSafeFireBarrel;

	void BarrelHoles_ColorBase()
	{
		m_OT_IsSafeFireBarrel = false;
		RegisterNetSyncVariableBool("m_OT_IsSafeFireBarrel");
	}

	void OT_SetSafeFireBarrel(bool state)
	{
		m_OT_IsSafeFireBarrel = state;
		SetSynchDirty();
	}

	override void CreateAreaDamage()
	{
		if (m_OT_IsSafeFireBarrel)
		{
			DestroyAreaDamage();
			return;
		}
		super.CreateAreaDamage();
	}

	override protected void SpendFireConsumable(float amount)
	{
		if (m_OT_IsSafeFireBarrel)
			return;
		super.SpendFireConsumable(amount);
	}

	override protected void BurnItemsInFireplace()
	{
		if (GetGame().IsServer() && m_OT_IsSafeFireBarrel)
		{
			GameInventory inv = GetInventory();
			if (!inv)
				return;

			CargoBase cargo = inv.GetCargo();
			if (cargo)
			{
				for (int i = cargo.GetItemCount() - 1; i >= 0; i--)
				{
					ItemBase item = ItemBase.Cast(cargo.GetItem(i));
					if (!item)
						continue;

					AddDamageToItemByFireEx(item, false, false);
					if (item.GetHealth("", "Health") <= 0 && !item.IsKindOf("Grenade_Base"))
					{
						item.Delete();
						continue;
					}
					AddTemperatureToItemByFire(item);
					AddWetnessToItem(item, -PARAM_WET_HEATING_DECREASE_COEF);
				}
			}

			for (int j = 0; j < inv.AttachmentCount(); j++)
			{
				ItemBase att = ItemBase.Cast(inv.GetAttachmentFromIndex(j));
				if (!att)
					continue;
				AddTemperatureToItemByFire(att);
				AddWetnessToItem(att, -PARAM_WET_HEATING_DECREASE_COEF);
			}
			return;
		}
		super.BurnItemsInFireplace();
	}
}
