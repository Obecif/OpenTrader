modded class CarScript
{
	bool m_OT_Locked;
	bool m_OT_HasKey;
	int m_OT_KeyHash;
	string m_OT_LastDriverId;
	int m_OT_CleanupStrikes;

	void CarScript()
	{
		m_OT_Locked = false;
		m_OT_HasKey = false;
		m_OT_KeyHash = 0;
		m_OT_LastDriverId = "";
		m_OT_CleanupStrikes = 0;

		RegisterNetSyncVariableBool("m_OT_Locked");
		RegisterNetSyncVariableBool("m_OT_HasKey");
		RegisterNetSyncVariableInt("m_OT_KeyHash");
	}

	bool OT_IsLocked()
	{
		return m_OT_Locked;
	}

	void OT_SyncLockState()
	{
		SetSynchDirty();
	}

	void OT_CloseAllDoors()
	{
		array<string> doorAnims = {"DoorsDriver", "DoorsCoDriver", "DoorsCargo1", "DoorsCargo2", "DoorsHood", "DoorsTrunk"};
		for (int i = 0; i < doorAnims.Count(); i++)
		{
			string phaseName = doorAnims.Get(i);
			if (GetAnimationPhase(phaseName) > 0.01)
				SetAnimationPhase(phaseName, 0.0);
		}
	}

	override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		DayZGame game = DayZGame.Cast(GetGame());
		if (game && game.OT_InSafezoneRadius(GetPosition()))
			return;
		super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
	}

	override void OnStoreSave(ParamsWriteContext ctx)
	{
		super.OnStoreSave(ctx);
		ctx.Write(OT_Const.VEH_PERSIST_MAGIC);
		ctx.Write(m_OT_Locked);
		ctx.Write(m_OT_HasKey);
		ctx.Write(m_OT_KeyHash);
		ctx.Write(m_OT_LastDriverId);
		ctx.Write(m_OT_CleanupStrikes);
	}

	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;

		int magic = 0;
		if (!ctx.Read(magic) || magic != OT_Const.VEH_PERSIST_MAGIC)
			return true;

		bool locked = false;
		bool hasKey = false;
		int keyHash = 0;
		string lastDriver = "";
		int strikes = 0;

		if (ctx.Read(locked)) m_OT_Locked = locked;
		if (ctx.Read(hasKey)) m_OT_HasKey = hasKey;
		if (ctx.Read(keyHash)) m_OT_KeyHash = keyHash;
		if (ctx.Read(lastDriver)) m_OT_LastDriverId = lastDriver;
		if (ctx.Read(strikes)) m_OT_CleanupStrikes = strikes;

		return true;
	}

	override void OnEngineStart()
	{
		PlayerBase driver = PlayerBase.Cast(CrewMember(DayZPlayerConstants.VEHICLESEAT_DRIVER));
		if (driver && driver.GetIdentity())
		{
			if (GetGame().IsServer())
				m_OT_LastDriverId = driver.GetIdentity().GetId();
			super.OnEngineStart();
			return;
		}

		// Null-safe path when remote driver identity is unavailable or AI drives
		super.OnEngineStart();
	}

	override bool CanDisplayAttachmentSlot(int slot_id)
	{
		if (!super.CanDisplayAttachmentSlot(slot_id))
			return false;
		return !m_OT_Locked;
	}

	override bool CanDisplayCargo()
	{
		if (!super.CanDisplayCargo())
			return false;
		return !m_OT_Locked;
	}

	override bool CanReceiveAttachment(EntityAI attachment, int slotId)
	{
		if (m_OT_Locked)
			return false;
		return super.CanReceiveAttachment(attachment, slotId);
	}

	override bool CanReleaseAttachment(EntityAI attachment)
	{
		if (m_OT_Locked)
			return false;
		return super.CanReleaseAttachment(attachment);
	}

	override bool CanReceiveItemIntoCargo(EntityAI item)
	{
		if (m_OT_Locked)
			return false;
		return super.CanReceiveItemIntoCargo(item);
	}

	override bool CanReleaseCargo(EntityAI cargo)
	{
		if (m_OT_Locked)
			return false;
		return super.CanReleaseCargo(cargo);
	}

	override void SetActions()
	{
		super.SetActions();
		AddAction(OT_ActionLockVehicle);
		AddAction(OT_ActionUnlockVehicle);
	}
}

modded class BoatScript
{
	string m_OT_LastDriverId;
	int m_OT_CleanupStrikes;

	void BoatScript()
	{
		m_OT_LastDriverId = "";
		m_OT_CleanupStrikes = 0;
	}

	override void OnStoreSave(ParamsWriteContext ctx)
	{
		super.OnStoreSave(ctx);
		ctx.Write(OT_Const.VEH_PERSIST_MAGIC);
		ctx.Write(m_OT_LastDriverId);
		ctx.Write(m_OT_CleanupStrikes);
	}

	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;

		int magic = 0;
		if (!ctx.Read(magic) || magic != OT_Const.VEH_PERSIST_MAGIC)
			return true;

		string lastDriver = "";
		int strikes = 0;
		if (ctx.Read(lastDriver)) m_OT_LastDriverId = lastDriver;
		if (ctx.Read(strikes)) m_OT_CleanupStrikes = strikes;

		return true;
	}

	override void OnEngineStart()
	{
		PlayerBase driver = PlayerBase.Cast(CrewMember(DayZPlayerConstants.VEHICLESEAT_DRIVER));
		if (driver && driver.GetIdentity() && GetGame().IsServer())
			m_OT_LastDriverId = driver.GetIdentity().GetId();
		super.OnEngineStart();
	}

	override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		DayZGame game = DayZGame.Cast(GetGame());
		if (game && game.OT_InSafezoneRadius(GetPosition()))
			return;
		super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
	}
}
