class OT_SafeZoneTrigger: CylinderTrigger
{
	protected float m_OT_Radius;
	protected float m_OT_ExitTimeout;
	protected bool m_OT_RemoveAnimals;
	protected bool m_OT_RemoveInfected;
	protected bool m_OT_RemoveEAI;
	protected bool m_OT_ShowDebug;
	protected Shape m_OT_DebugShape;

	void OT_Configure(float radius, float exitTimeout, bool rmAnimals, bool rmInfected, bool rmEAI, bool showDebug)
	{
		m_OT_Radius = Math.Max(1.0, radius);
		m_OT_ExitTimeout = Math.Max(0.0, exitTimeout);
		m_OT_RemoveAnimals = rmAnimals;
		m_OT_RemoveInfected = rmInfected;
		m_OT_RemoveEAI = rmEAI;
		m_OT_ShowDebug = showDebug;

		SetCollisionCylinderTwoWay(m_OT_Radius, -20.0, 60.0);
		if (m_OT_DebugShape)
			Debug.RemoveShape(m_OT_DebugShape);
		if (m_OT_ShowDebug && !GetGame().IsDedicatedServer())
		{
			m_OT_DebugShape = Debug.DrawSphere(GetPosition(), m_OT_Radius, ARGB(60, 56, 186, 122), ShapeFlags.TRANSP | ShapeFlags.WIREFRAME);
		}
	}

	override void EEDelete(EntityAI parent)
	{
		if (m_OT_DebugShape)
			Debug.RemoveShape(m_OT_DebugShape);
		super.EEDelete(parent);
	}

	override void EOnInit(IEntity other, int extra)
	{
		if (m_OT_Radius > 0.0)
			SetCollisionCylinderTwoWay(m_OT_Radius, -20.0, 60.0);
		else
			SetCollisionCylinderTwoWay(10.0, -20.0, 60.0);
	}

	override protected bool CanAddObjectAsInsider(Object object)
	{
		if (!object)
			return false;
		if (object.IsInherited(PlayerBase))
			return true;
		if (object.IsInherited(Transport))
			return true;
		if (object.IsInherited(ZombieBase))
			return m_OT_RemoveInfected;
		if (object.IsInherited(AnimalBase))
			return m_OT_RemoveAnimals;
		if (m_OT_RemoveEAI && object.IsKindOf("eAIBase"))
			return true;
		return false;
	}

	override protected bool ShouldRemoveInsider(TriggerInsider insider)
	{
		if (!insider || !insider.GetObject())
			return true;
		return super.ShouldRemoveInsider(insider);
	}

	protected bool OT_TryRemoveThreat(Object obj)
	{
		if (!obj)
			return false;
		EntityAI ent = EntityAI.Cast(obj);
		if (ent && ent.IsSetForDeletion())
			return false;

		if (m_OT_RemoveInfected && obj.IsInherited(ZombieBase))
		{
			GetGame().ObjectDelete(obj);
			return true;
		}
		if (m_OT_RemoveAnimals && obj.IsInherited(AnimalBase))
		{
			GetGame().ObjectDelete(obj);
			return true;
		}
		if (m_OT_RemoveEAI && obj.IsKindOf("eAIBase"))
		{
			GetGame().ObjectDelete(obj);
			return true;
		}
		return false;
	}

	override protected void OnEnterServerEvent(TriggerInsider insider)
	{
		super.OnEnterServerEvent(insider);
		if (!insider || !insider.GetObject())
			return;

		Object obj = insider.GetObject();
		if (OT_TryRemoveThreat(obj))
			return;

		Transport tr = Transport.Cast(obj);
		if (tr)
		{
			tr.SetAllowDamage(false);
			return;
		}

		PlayerBase player = PlayerBase.Cast(obj);
		if (player && !player.OT_IsTraderNPC())
			player.OT_EnterSafeZone();
	}

	override protected void OnStayServerEvent(TriggerInsider insider, float deltaTime)
	{
		if (!insider || !insider.GetObject() || !insider.GetObject().IsAlive())
			return;

		Object obj = insider.GetObject();
		if (OT_TryRemoveThreat(obj))
			return;

		super.OnStayServerEvent(insider, deltaTime);
	}

	override protected void OnLeaveServerEvent(TriggerInsider insider)
	{
		super.OnLeaveServerEvent(insider);
		if (!insider || !insider.GetObject())
			return;

		Object obj = insider.GetObject();
		Transport tr = Transport.Cast(obj);
		if (tr)
		{
			tr.SetAllowDamage(true);
			return;
		}

		PlayerBase player = PlayerBase.Cast(obj);
		if (player && !player.OT_IsTraderNPC())
			player.OT_LeaveSafeZone(m_OT_ExitTimeout);
	}
}
