modded class MissionServer
{
	protected float m_OT_CleanupElapsed = 0.0;
	protected ref array<Object> m_OT_SpawnedWorldObjects;
	protected ref array<OT_SafeZoneTrigger> m_OT_SafeZoneTriggers;

	override void OnInit()
	{
		super.OnInit();

		m_OT_SpawnedWorldObjects = new array<Object>;
		m_OT_SafeZoneTriggers = new array<OT_SafeZoneTrigger>;

		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return;

		OT_CatalogStore catalog = game.OT_GetCatalog();
		OT_ConfigParser.LoadAll(catalog);
	}

	override void OnMissionStart()
	{
		super.OnMissionStart();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OT_InitializeWorld, 1500, false);
	}

	protected void OT_InitializeWorld()
	{
		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return;
		OT_CatalogStore catalog = game.OT_GetCatalog();
		if (!catalog || !catalog.IsLoaded)
			return;

		OT_SpawnWorldEntities(catalog);
		OT_SpawnSafeZones(catalog);
		OT_VehicleService.RunVehicleCleanup(catalog);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OT_ApplyNPCOrientations, 1000, false);
	}

	protected void OT_ApplyNPCOrientations()
	{
		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return;
		OT_CatalogStore catalog = game.OT_GetCatalog();
		if (!catalog || !m_OT_SpawnedWorldObjects)
			return;

		int limit = Math.Min(m_OT_SpawnedWorldObjects.Count(), catalog.WorldObjects.Count());
		for (int i = 0; i < limit; i++)
		{
			Object obj = m_OT_SpawnedWorldObjects.Get(i);
			OT_WorldObjectDef def = catalog.WorldObjects.Get(i);
			if (!obj || !def)
				continue;
			PlayerBase npc = PlayerBase.Cast(obj);
			if (npc)
			{
				npc.SetOrientation(def.Orientation);
				npc.SetAllowDamage(false);
				if (npc.GetStatEnergy()) npc.GetStatEnergy().Set(npc.GetStatEnergy().GetMax());
				if (npc.GetStatWater()) npc.GetStatWater().Set(npc.GetStatWater().GetMax());
			}
		}
	}

	override void OnEvent(EventType eventTypeId, Param params)
	{
		if (eventTypeId == ChatMessageEventTypeID)
		{
			ChatMessageEventParams chatParams;
			if (Class.CastTo(chatParams, params))
			{
				string text = OT_ConfigHelper.TrimAll(chatParams.param3);
				if (text == "/ot_reload")
				{
					string senderName = chatParams.param2;
					OT_HandleAdminReload(senderName);
					return;
				}
			}
		}
		super.OnEvent(eventTypeId, params);
	}

	protected void OT_HandleAdminReload(string senderName)
	{
		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return;
		OT_CatalogStore catalog = game.OT_GetCatalog();
		if (!catalog)
			return;

		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);

		PlayerBase adminPlayer = null;
		for (int i = 0; i < players.Count(); i++)
		{
			PlayerBase pb = PlayerBase.Cast(players.Get(i));
			if (!pb || !pb.GetIdentity())
				continue;
			if (pb.GetIdentity().GetName() == senderName && catalog.IsAdminUID(pb.GetIdentity().GetPlainId()))
			{
				adminPlayer = pb;
				break;
			}
		}
		if (!adminPlayer)
			return;

		OT_ConfigParser.LoadAll(catalog);
		for (int j = 0; j < players.Count(); j++)
		{
			PlayerBase target = PlayerBase.Cast(players.Get(j));
			if (target && target.GetIdentity())
				OT_NetworkSync.SendCatalogToPlayer(target, catalog);
		}
		OT_NetworkSync.SendNotification(adminPlayer, "#STR_OT_RELOADED", 4.5);
		OT_Logger.LogServer("Admin " + senderName + " reloaded OpenTrader configs.");
	}

	protected void OT_SpawnWorldEntities(OT_CatalogStore catalog)
	{
		if (!catalog || !catalog.WorldObjects)
			return;

		for (int i = 0; i < catalog.WorldObjects.Count(); i++)
		{
			OT_WorldObjectDef def = catalog.WorldObjects.Get(i);
			if (!def || def.ClassName == "")
				continue;

			if (!OT_ConfigHelper.IsValidClassname(def.ClassName))
			{
				OT_Logger.LogServer("WARNING: Skipping invalid world object classname: " + def.ClassName);
				continue;
			}

			Object obj = GetGame().CreateObject(def.ClassName, def.Position, false, false, true);
			if (!obj)
				continue;

			obj.SetPosition(def.Position);
			obj.SetOrientation(def.Orientation);
			obj.SetAllowDamage(false);
			obj.Update();

			m_OT_SpawnedWorldObjects.Insert(obj);

			PlayerBase npc = PlayerBase.Cast(obj);
			if (npc && def.MarkerIndex >= 0)
			{
				npc.OT_SetMarkerIndex(def.MarkerIndex);
				npc.SetAllowDamage(false);
			}

			BuildingBase bld = BuildingBase.Cast(obj);
			if (bld && def.MarkerIndex >= 0)
			{
				bld.OT_SetMarkerIndex(def.MarkerIndex);
			}

			BarrelHoles_ColorBase barrel = BarrelHoles_ColorBase.Cast(obj);
			if (barrel && catalog.Vars && DayZGame.Cast(GetGame()).OT_InSafezoneRadius(def.Position))
			{
				barrel.OT_SetSafeFireBarrel(true);
				if (barrel.GetInventory())
				{
					barrel.GetInventory().CreateAttachment("Firewood");
					barrel.GetInventory().CreateAttachment("Rag");
				}
				barrel.StartFire(true);
			}

			EntityAI ent = EntityAI.Cast(obj);
			if (ent && def.Attachments && def.Attachments.Count() > 0)
			{
				EntityAI lastWeapon = null;
				EntityAI lastChild = null;
				for (int j = 0; j < def.Attachments.Count(); j++)
				{
					string attCls = def.Attachments.Get(j);
					if (attCls == "" || !OT_ConfigHelper.IsValidClassname(attCls))
						continue;

					EntityAI attached = null;
					if (lastChild && lastChild.GetInventory())
						attached = lastChild.GetInventory().CreateAttachment(attCls);
					if (!attached && lastWeapon && lastWeapon.GetInventory())
						attached = lastWeapon.GetInventory().CreateAttachment(attCls);
					if (!attached && ent.GetInventory())
						attached = ent.GetInventory().CreateAttachment(attCls);
					if (!attached && ent.GetInventory())
						attached = ent.GetInventory().CreateInInventory(attCls);

					if (attached)
					{
						if (attached.IsInherited(Weapon_Base))
						{
							lastWeapon = attached;
							lastChild = null;
						}
						else if (lastWeapon && attached.GetHierarchyParent() == lastWeapon)
						{
							lastChild = attached;
						}
					}
				}
			}
		}

		OT_Logger.LogServer("Spawned " + m_OT_SpawnedWorldObjects.Count() + " trader/world object(s).");
	}

	protected void OT_SpawnSafeZones(OT_CatalogStore catalog)
	{
		if (!catalog || !catalog.Markers)
			return;

		for (int i = 0; i < catalog.Markers.Count(); i++)
		{
			OT_MarkerDef m = catalog.Markers.Get(i);
			if (!m || m.SafezoneRadius < 1)
				continue;

			OT_SafeZoneTrigger trig = OT_SafeZoneTrigger.Cast(GetGame().CreateObjectEx("OT_SafeZoneTrigger", m.Position, ECE_LOCAL));
			if (!trig)
				continue;

			trig.SetPosition(m.Position);
			trig.OT_Configure(m.SafezoneRadius, catalog.Vars.SafezoneTimeout, catalog.Vars.SafezoneRemoveAnimals, catalog.Vars.SafezoneRemoveInfected, catalog.Vars.SafezoneRemoveEAI, catalog.Vars.SafezoneShowDebugShapes);
			trig.Update();
			m_OT_SafeZoneTriggers.Insert(trig);
		}

		OT_Logger.LogServer("Spawned " + m_OT_SafeZoneTriggers.Count() + " safezone trigger(s).");
	}

	protected void OT_RetrySyncPlayer(PlayerBase player, int attempt)
	{
		if (!player || !player.GetIdentity())
			return;
		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return;
		OT_CatalogStore catalog = game.OT_GetCatalog();
		if (catalog && catalog.IsLoaded)
		{
			OT_NetworkSync.SendCatalogToPlayer(player, catalog);
			return;
		}
		if (attempt < 20)
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OT_RetrySyncPlayer, 500, false, player, attempt + 1);
	}

	override void InvokeOnConnect(PlayerBase player, PlayerIdentity identity)
	{
		super.InvokeOnConnect(player, identity);
		if (!player || !identity)
			return;

		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return;
		OT_CatalogStore catalog = game.OT_GetCatalog();
		if (catalog && catalog.IsLoaded)
			OT_NetworkSync.SendCatalogToPlayer(player, catalog);
		else
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OT_RetrySyncPlayer, 500, false, player, 0);
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);

		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return;
		OT_CatalogStore catalog = game.OT_GetCatalog();
		if (!catalog || !catalog.IsLoaded || catalog.Vars.VehicleCleanupTimerMinutes <= 0.0)
			return;

		m_OT_CleanupElapsed += timeslice;
		float interval = catalog.Vars.VehicleCleanupTimerMinutes * 60.0;
		if (m_OT_CleanupElapsed >= interval)
		{
			m_OT_CleanupElapsed = 0.0;
			OT_VehicleService.RunVehicleCleanup(catalog);
		}
	}
}
