modded class PlayerBase
{
	int m_OT_MarkerIndex;
	bool m_OT_IsInSafeZone;
	bool m_OT_IsAdminFlag;
	bool m_OT_DataSynced;
	int m_OT_LastBuyTime;
	int m_OT_LastSellTime;
	protected int m_OT_SafeZoneCount;
	OT_TraderMenu m_OT_ActiveMenu;

	void PlayerBase()
	{
		m_OT_MarkerIndex = -1;
		m_OT_IsInSafeZone = false;
		m_OT_IsAdminFlag = false;
		m_OT_DataSynced = false;
		m_OT_LastBuyTime = 0;
		m_OT_LastSellTime = 0;
		m_OT_SafeZoneCount = 0;

		RegisterNetSyncVariableInt("m_OT_MarkerIndex");
		RegisterNetSyncVariableBool("m_OT_IsInSafeZone");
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

	bool OT_IsTraderNPC()
	{
		return (m_OT_MarkerIndex >= 0);
	}

	bool OT_IsInSafeZone()
	{
		return m_OT_IsInSafeZone;
	}

	void OT_SetAdmin(bool state)
	{
		m_OT_IsAdminFlag = state;
	}

	bool OT_IsAdmin()
	{
		return m_OT_IsAdminFlag;
	}

	void OT_SetSynced(bool state)
	{
		m_OT_DataSynced = state;
	}

	bool OT_IsSynced()
	{
		return m_OT_DataSynced;
	}

	void OT_EnterSafeZone()
	{
		if (!GetGame().IsServer() || OT_IsTraderNPC())
			return;

		int prev = m_OT_SafeZoneCount;
		m_OT_SafeZoneCount++;
		if (prev == 0)
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(OT_OnExitSafeZoneComplete);

		if (!m_OT_IsInSafeZone)
		{
			m_OT_IsInSafeZone = true;
			SetAllowDamage(false);
			SetSynchDirty();
			if (GetIdentity())
				OT_NetworkSync.SendNotification(this, "#STR_OT_SZ_ENTERED", 3.5);
		}
		if (GetIdentity())
			OT_NetworkSync.SendSafeZoneState(this, true, 0.0);
	}

	void OT_LeaveSafeZone(float exitTimeout)
	{
		if (!GetGame().IsServer() || OT_IsTraderNPC())
			return;

		if (m_OT_SafeZoneCount > 0)
			m_OT_SafeZoneCount--;

		if (m_OT_IsInSafeZone && m_OT_SafeZoneCount == 0)
		{
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(OT_OnExitSafeZoneComplete);
			if (exitTimeout <= 0.1 || !GetIdentity())
			{
				OT_OnExitSafeZoneComplete();
			}
			else
			{
				GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OT_OnExitSafeZoneComplete, Math.Round(exitTimeout * 1000.0), false);
				OT_NetworkSync.SendSafeZoneState(this, false, exitTimeout);
			}
		}
	}

	protected void OT_OnExitSafeZoneComplete()
	{
		if (!GetGame().IsServer())
			return;
		if (m_OT_SafeZoneCount > 0)
			return;

		bool vppGod = false;
		bool cotGod = false;
		EnScript.GetClassVar(this, "hasGodmode", 0, vppGod);
		EnScript.GetClassVar(this, "m_COT_GodMode", 0, cotGod);
		if (!vppGod && !cotGod)
			SetAllowDamage(true);

		m_OT_IsInSafeZone = false;
		SetSynchDirty();
		if (GetIdentity())
			OT_NetworkSync.SendNotification(this, "#STR_OT_SZ_LEFT", 3.5);
	}

	override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		if (m_OT_IsInSafeZone || OT_IsTraderNPC())
			return;
		super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
	}

	override void EEKilled(Object killer)
	{
		if (GetGame().IsServer())
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(OT_OnExitSafeZoneComplete);
		super.EEKilled(killer);
	}

	override void EEDelete(EntityAI parent)
	{
		if (GetGame().IsServer())
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(OT_OnExitSafeZoneComplete);
		super.EEDelete(parent);
	}

	override void SetActions(out TInputActionMap InputActionMap)
	{
		super.SetActions(InputActionMap);
		AddAction(OT_ActionOpenTrade, InputActionMap);
		AddAction(OT_ActionLockVehicleInside, InputActionMap);
		AddAction(OT_ActionUnlockVehicleInside, InputActionMap);
	}

	override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
	{
		if (rpc_type >= EOpenTraderRPC.RPC_OT_SYNC_BEGIN && rpc_type <= EOpenTraderRPC.RPC_OT_SELLABLE_VEHICLES)
		{
			if (GetGame().IsServer())
			{
				if (rpc_type == EOpenTraderRPC.RPC_OT_BUY_ITEM)
					OT_TransactionEngine.HandleBuyRPC(this, sender, ctx);
				else if (rpc_type == EOpenTraderRPC.RPC_OT_SELL_ITEM)
					OT_TransactionEngine.HandleSellRPC(this, sender, ctx);
				else if (rpc_type == EOpenTraderRPC.RPC_OT_QUERY_SELLABLE_VEHICLES)
					OT_NetworkSync.HandleQuerySellableVehicles(this, sender, ctx);
			}
			else
			{
				OT_NetworkSync.HandleClientRPC(this, rpc_type, ctx);
			}
			return;
		}
		super.OnRPC(sender, rpc_type, ctx);
	}
}
