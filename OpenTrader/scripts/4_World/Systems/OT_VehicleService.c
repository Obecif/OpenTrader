class OT_VehicleService
{
	protected static int s_LastKeyHash = 0;

	static string CheckSpawnAreaFree(OT_MarkerDef marker)
	{
		if (!marker || marker.VehicleSpawn == vector.Zero)
			return "BLOCKED";

		vector size = "3 4 9";
		array<Object> excluded = new array<Object>;
		array<Object> nearby = new array<Object>;
		GetGame().IsBoxColliding(marker.VehicleSpawn, marker.VehicleSpawnOri, size, excluded, nearby);

		for (int i = 0; i < nearby.Count(); i++)
		{
			Object obj = nearby.Get(i);
			if (!obj)
				continue;
			if (obj.IsInherited(BuildingBase) || obj.IsInherited(House) || obj.IsInherited(Trigger))
				continue;
			return obj.GetType();
		}
		return "FREE";
	}

	static int GenerateUniqueKeyHash()
	{
		int h = Math.RandomIntInclusive(100000, 2000000000);
		if (h == 0 || h == s_LastKeyHash)
			h = h + 1;
		s_LastKeyHash = h;
		return h;
	}

	static OT_VehicleKeyBase CreateVehicleKeyForPlayer(PlayerBase player, int existingHash = 0, string keyClass = "OT_VehicleKey", out bool placedOnGround = false)
	{
		placedOnGround = false;
		if (!player)
			return null;
		if (!OT_ConfigHelper.IsValidClassname(keyClass))
			keyClass = "OT_VehicleKey";

		InventoryLocationType locType;
		EntityAI ent = OT_InventoryHelper.CreateItemInPlayerInventory(keyClass, player, locType, true);
		OT_VehicleKeyBase key = OT_VehicleKeyBase.Cast(ent);
		if (!key)
		{
			if (ent)
				GetGame().ObjectDelete(ent);
			return null;
		}
		if (locType == InventoryLocationType.GROUND)
			placedOnGround = true;

		int hash = existingHash;
		if (hash <= 0)
			hash = GenerateUniqueKeyHash();
		key.OT_SetKeyHash(hash);
		return key;
	}

	static bool SpawnPurchasedVehicle(OT_MarkerDef marker, string vehicleType, int keyHash, OT_CatalogStore catalog, string ownerId = "")
	{
		if (!marker || marker.VehicleSpawn == vector.Zero || !OT_ConfigHelper.IsValidClassname(vehicleType))
			return false;

		float surfaceY = GetGame().SurfaceY(marker.VehicleSpawn[0], marker.VehicleSpawn[2]);
		EntityAI veh = null;
		if (marker.VehicleSpawn[1] > surfaceY + 0.25)
		{
			veh = EntityAI.Cast(GetGame().CreateObjectEx(vehicleType, marker.VehicleSpawn, ECE_CREATEPHYSICS | ECE_SETUP));
			if (veh)
				veh.SetPosition(marker.VehicleSpawn);
		}
		else
		{
			veh = EntityAI.Cast(GetGame().CreateObjectEx(vehicleType, marker.VehicleSpawn, ECE_PLACE_ON_SURFACE));
		}
		if (!veh)
			return false;

		veh.SetOrientation(marker.VehicleSpawnOri);
		veh.SetDirection(veh.GetDirection());

		if (catalog)
		{
			OT_VehiclePartsDef partsDef = catalog.GetVehicleParts(vehicleType);
			if (partsDef && partsDef.Parts)
			{
				for (int i = 0; i < partsDef.Parts.Count(); i++)
				{
					string partCls = partsDef.Parts.Get(i);
					if (partCls == "" || !OT_ConfigHelper.IsValidClassname(partCls))
						continue;
					EntityAI attached = veh.GetInventory().CreateAttachment(partCls);
					if (!attached)
						veh.GetInventory().CreateInInventory(partCls);
				}
			}
		}

		CarScript car = CarScript.Cast(veh);
		if (car)
		{
			car.Fill(CarFluid.FUEL, car.GetFluidCapacity(CarFluid.FUEL));
			car.Fill(CarFluid.OIL, car.GetFluidCapacity(CarFluid.OIL));
			car.Fill(CarFluid.BRAKE, car.GetFluidCapacity(CarFluid.BRAKE));
			car.Fill(CarFluid.COOLANT, car.GetFluidCapacity(CarFluid.COOLANT));
			car.Fill(CarFluid.USER1, car.GetFluidCapacity(CarFluid.USER1));
			car.Fill(CarFluid.USER2, car.GetFluidCapacity(CarFluid.USER2));
			car.Fill(CarFluid.USER3, car.GetFluidCapacity(CarFluid.USER3));
			car.Fill(CarFluid.USER4, car.GetFluidCapacity(CarFluid.USER4));

			car.m_OT_LastDriverId = ownerId;
			if (keyHash > 0)
			{
				car.m_OT_Locked = true;
				car.m_OT_HasKey = true;
				car.m_OT_KeyHash = keyHash;
			}
			car.OT_SyncLockState();
		}

		BoatScript boat = BoatScript.Cast(veh);
		if (boat)
		{
			boat.Fill(BoatFluid.FUEL, boat.GetFluidCapacity(BoatFluid.FUEL));
			boat.m_OT_LastDriverId = ownerId;
		}

		return true;
	}

	static bool IsTransportEmpty(Transport transport)
	{
		if (!transport)
			return false;
		for (int c = 0; c < transport.CrewSize(); c++)
		{
			if (transport.CrewMember(c))
				return false;
		}
		return true;
	}

	static void FindVehiclesInSpawnZone(OT_MarkerDef marker, string driverId, bool isAdmin, string filterClass, out array<Transport> outVehicles)
	{
		if (!outVehicles)
			outVehicles = new array<Transport>;
		outVehicles.Clear();

		if (!marker || marker.VehicleSpawn == vector.Zero)
			return;

		string filterLower = filterClass;
		filterLower.ToLower();

		vector size = "3 5 9";
		array<Object> excluded = new array<Object>;
		array<Object> nearby = new array<Object>;
		if (!GetGame().IsBoxColliding(marker.VehicleSpawn, marker.VehicleSpawnOri, size, excluded, nearby))
			return;

		for (int i = 0; i < nearby.Count(); i++)
		{
			Transport tr = Transport.Cast(nearby.Get(i));
			if (!tr || tr.IsSetForDeletion() || tr.IsDamageDestroyed() || !IsTransportEmpty(tr))
				continue;

			if (filterLower != "")
			{
				string tLow = tr.GetType();
				tLow.ToLower();
				if (tLow != filterLower)
					continue;
			}

			bool allowed = isAdmin;
			if (!allowed && driverId != "")
			{
				CarScript cs = CarScript.Cast(tr);
				if (cs && cs.m_OT_LastDriverId == driverId)
					allowed = true;
				BoatScript bs = BoatScript.Cast(tr);
				if (bs && bs.m_OT_LastDriverId == driverId)
					allowed = true;
			}

			if (allowed)
				outVehicles.Insert(tr);
		}
	}

	static void RunVehicleCleanup(OT_CatalogStore catalog)
	{
		if (!GetGame().IsServer() || !catalog || !catalog.Markers)
			return;

		int unlockedCount = 0;
		vector size = "3 5 9";
		for (int i = 0; i < catalog.Markers.Count(); i++)
		{
			OT_MarkerDef marker = catalog.Markers.Get(i);
			if (!marker || marker.VehicleSpawn == vector.Zero)
				continue;

			array<Object> excluded = new array<Object>;
			array<Object> nearby = new array<Object>;
			if (!GetGame().IsBoxColliding(marker.VehicleSpawn, marker.VehicleSpawnOri, size, excluded, nearby))
				continue;

			for (int j = 0; j < nearby.Count(); j++)
			{
				CarScript car = CarScript.Cast(nearby.Get(j));
				if (!car || car.IsSetForDeletion() || !IsTransportEmpty(car))
					continue;
				if (!car.m_OT_Locked)
				{
					car.m_OT_CleanupStrikes = 0;
					continue;
				}
				car.m_OT_CleanupStrikes++;
				if (car.m_OT_CleanupStrikes >= OT_Const.CLEANUP_UNLOCK_STRIKES)
				{
					car.m_OT_Locked = false;
					car.m_OT_CleanupStrikes = 0;
					car.OT_SyncLockState();
					unlockedCount++;
					OT_Logger.LogServer("Cleanup unlocked abandoned vehicle " + car.GetType() + " at marker " + i);
				}
			}
		}

		if (unlockedCount > 0)
			OT_Logger.LogServer("Vehicle cleanup unlocked " + unlockedCount + " vehicle(s).");
	}
}
