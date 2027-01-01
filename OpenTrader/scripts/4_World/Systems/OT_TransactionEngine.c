class OT_TransactionEngine
{
	protected static bool ValidateRequest(PlayerBase player, PlayerIdentity sender, int markerIndex, int itemId, out OT_CatalogStore catalog, out OT_MarkerDef marker, out OT_CatalogItem item)
	{
		catalog = null;
		marker = null;
		item = null;

		if (!player || !player.GetIdentity())
			return false;
		if (!sender || sender.GetId() != player.GetIdentity().GetId())
		{
			OT_Logger.LogServer("SECURITY: Blocked spoofed trade RPC");
			return false;
		}
		if (!player.IsAlive() || player.IsUnconscious() || player.IsRestrained() || player.IsInVehicle())
			return false;

		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return false;
		catalog = game.OT_GetCatalog();
		if (!catalog || !catalog.IsLoaded)
			return false;

		marker = catalog.GetMarkerByIndex(markerIndex);
		item = catalog.GetItemById(itemId);
		if (!marker || !item)
			return false;

		if (item.TraderId != marker.TraderId)
		{
			OT_Logger.LogServer("SECURITY: Cross-trader exploit attempt by " + player.GetIdentity().GetPlainId() + " marker=" + markerIndex + " item=" + itemId);
			return false;
		}

		float allowedDist = Math.Clamp(catalog.Vars.TradingDistance, 1.0, 10.0) + 1.5;
		if (vector.Distance(player.GetPosition(), marker.Position) > allowedDist)
		{
			OT_Logger.LogServer("SECURITY: Out-of-range trade attempt by " + player.GetIdentity().GetPlainId());
			return false;
		}

		return true;
	}

	static void HandleBuyRPC(PlayerBase player, PlayerIdentity sender, ParamsReadContext ctx)
	{
		int markerIndex = -1;
		int itemId = -1;
		if (!ctx.Read(markerIndex) || !ctx.Read(itemId))
			return;

		OT_CatalogStore catalog;
		OT_MarkerDef marker;
		OT_CatalogItem item;
		if (!ValidateRequest(player, sender, markerIndex, itemId, catalog, marker, item))
			return;

		int now = GetGame().GetTime();
		if (now - player.m_OT_LastBuyTime < catalog.Vars.BuySellTimer * 1000.0)
			return;
		player.m_OT_LastBuyTime = now;

		if (item.BuyPrice < 0)
		{
			OT_NetworkSync.SendNotification(player, "#STR_OT_CANT_BUY", 4.0);
			return;
		}

		int balance = OT_InventoryHelper.CountPlayerCurrency(player, catalog);
		if (balance < item.BuyPrice)
		{
			OT_NetworkSync.SendNotification(player, "#STR_OT_CANT_AFFORD", 4.0);
			return;
		}

		string playerTag = player.GetIdentity().GetName() + "(" + player.GetIdentity().GetPlainId() + ")";
		string itemCls = item.ClassName;
		int qtyMode = item.QuantityMode;

		// Duplicate existing vehicle key in hands
		if (qtyMode == OT_Const.QTY_KEY_DUPLICATE)
		{
			OT_VehicleKeyBase keyInHands = OT_VehicleKeyBase.Cast(player.GetHumanInventory().GetEntityInHands());
			if (!keyInHands || keyInHands.IsRuined() || keyInHands.OT_GetKeyHash() <= 0)
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_HOLD_VALID", 4.5);
				return;
			}
			int dupHash = keyInHands.OT_GetKeyHash();
			string keyType = keyInHands.GetType();
			bool changeGroundDup = false;
			OT_InventoryHelper.DeductPlayerCurrency(player, catalog, item.BuyPrice, changeGroundDup);
			bool keyGroundDup = false;
			if (!OT_VehicleService.CreateVehicleKeyForPlayer(player, dupHash, keyType, keyGroundDup))
			{
				bool refGroundDup = false;
				OT_InventoryHelper.GrantPlayerCurrency(player, catalog, item.BuyPrice, refGroundDup);
				if (refGroundDup)
					OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_FAILED #STR_OT_PLACED_ON_GROUND", 4.5);
				else
					OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_FAILED", 4.5);
				return;
			}
			OT_Logger.LogTrade(playerTag + " duplicated key " + keyType + " for " + item.BuyPrice);
			if (keyGroundDup || changeGroundDup)
				OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_DUPLICATED #STR_OT_PLACED_ON_GROUND", 4.5);
			else
				OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_DUPLICATED", 4.0);
			return;
		}

		// Issue replacement key for last-driven vehicle in spawn bay
		if (qtyMode == OT_Const.QTY_KEY_LOST)
		{
			array<Transport> vehs = null;
			OT_VehicleService.FindVehiclesInSpawnZone(marker, player.GetIdentity().GetId(), player.OT_IsAdmin(), "", vehs);
			if (!vehs || vehs.Count() == 0)
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_VEH_NONE_FOR_KEY", 4.5);
				return;
			}
			if (vehs.Count() > 1)
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_VEH_MULTI_FOR_KEY", 4.5);
				return;
			}
			CarScript car = CarScript.Cast(vehs.Get(0));
			if (!car)
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_VEH_NOT_SUPPORTED", 4.5);
				return;
			}

			bool changeGroundLost = false;
			OT_InventoryHelper.DeductPlayerCurrency(player, catalog, item.BuyPrice, changeGroundLost);
			bool keyGroundLost = false;
			OT_VehicleKeyBase newKey = OT_VehicleService.CreateVehicleKeyForPlayer(player, car.m_OT_KeyHash, "OT_VehicleKey", keyGroundLost);
			if (!newKey)
			{
				bool refGroundLost = false;
				OT_InventoryHelper.GrantPlayerCurrency(player, catalog, item.BuyPrice, refGroundLost);
				if (refGroundLost)
					OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_FAILED #STR_OT_PLACED_ON_GROUND", 4.5);
				else
					OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_FAILED", 4.5);
				return;
			}
			car.m_OT_HasKey = true;
			car.m_OT_KeyHash = newKey.OT_GetKeyHash();
			car.OT_SyncLockState();
			OT_Logger.LogTrade(playerTag + " bought lost key for " + car.GetType() + " price=" + item.BuyPrice);
			if (keyGroundLost || changeGroundLost)
				OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_CREATED #STR_OT_PLACED_ON_GROUND", 4.5);
			else
				OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_CREATED", 4.0);
			return;
		}

		// Vehicle purchase (with or without key)
		if (qtyMode == OT_Const.QTY_VEHICLE || qtyMode == OT_Const.QTY_VEHICLE_NO_KEY)
		{
			if (!OT_ConfigHelper.IsValidClassname(itemCls))
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_ITEM_INVALID", 4.5);
				return;
			}
			string blocker = OT_VehicleService.CheckSpawnAreaFree(marker);
			if (blocker != "FREE")
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_VEH_BLOCKED " + OT_ConfigHelper.GetItemDisplayName(blocker), 4.5);
				return;
			}

			bool changeGroundVeh = false;
			OT_InventoryHelper.DeductPlayerCurrency(player, catalog, item.BuyPrice, changeGroundVeh);
			int keyHash = 0;
			bool keyGroundVeh = false;
			OT_VehicleKeyBase createdKey = null;
			if (qtyMode == OT_Const.QTY_VEHICLE)
			{
				createdKey = OT_VehicleService.CreateVehicleKeyForPlayer(player, 0, "OT_VehicleKey", keyGroundVeh);
				if (!createdKey)
				{
					bool refGroundVehK = false;
					OT_InventoryHelper.GrantPlayerCurrency(player, catalog, item.BuyPrice, refGroundVehK);
					if (refGroundVehK)
						OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_FAILED #STR_OT_PLACED_ON_GROUND", 4.5);
					else
						OT_NetworkSync.SendNotification(player, "#STR_OT_KEY_FAILED", 4.5);
					return;
				}
				keyHash = createdKey.OT_GetKeyHash();
			}

			if (!OT_VehicleService.SpawnPurchasedVehicle(marker, itemCls, keyHash, catalog, player.GetIdentity().GetId()))
			{
				if (createdKey)
					GetGame().ObjectDelete(createdKey);
				bool refGroundVeh = false;
				OT_InventoryHelper.GrantPlayerCurrency(player, catalog, item.BuyPrice, refGroundVeh);
				if (refGroundVeh)
					OT_NetworkSync.SendNotification(player, "#STR_OT_DELIVERY_FAILED #STR_OT_PLACED_ON_GROUND", 4.5);
				else
					OT_NetworkSync.SendNotification(player, "#STR_OT_DELIVERY_FAILED", 4.5);
				return;
			}

			OT_Logger.LogTrade(playerTag + " bought vehicle " + itemCls + " price=" + item.BuyPrice);
			OT_NetworkSync.PushSellableVehicles(player, marker);
			string vehMsg = OT_ConfigHelper.GetItemDisplayName(itemCls) + " #STR_OT_VEH_SPAWNED";
			if (keyGroundVeh || changeGroundVeh)
				vehMsg = vehMsg + " #STR_OT_PLACED_ON_GROUND";
			OT_NetworkSync.SendNotification(player, vehMsg, 4.5);
			ScriptRPC resRpc = new ScriptRPC();
			resRpc.Write(false);
			resRpc.Send(player, EOpenTraderRPC.RPC_OT_BUY_RESULT, true, player.GetIdentity());
			return;
		}

		// Standard item / stack / weapon / magazine / steak purchase
		if (!OT_ConfigHelper.IsValidClassname(itemCls))
		{
			OT_NetworkSync.SendNotification(player, "#STR_OT_ITEM_INVALID", 4.5);
			return;
		}

		// Deduct BEFORE spawning to free slots and prevent currency-exchange self-deletion
		bool changeGroundItem = false;
		OT_InventoryHelper.DeductPlayerCurrency(player, catalog, item.BuyPrice, changeGroundItem);

		string dispName;
		bool onGround;
		bool stacked;
		bool isCurr = catalog.IsCurrencyClass(itemCls);
		bool ok = OT_InventoryHelper.DeliverPurchasedItem(player, itemCls, qtyMode, isCurr, dispName, onGround, stacked);
		if (!ok)
		{
			bool refGroundItem = false;
			OT_InventoryHelper.GrantPlayerCurrency(player, catalog, item.BuyPrice, refGroundItem);
			if (refGroundItem)
				OT_NetworkSync.SendNotification(player, "#STR_OT_DELIVERY_FAILED #STR_OT_PLACED_ON_GROUND", 4.5);
			else
				OT_NetworkSync.SendNotification(player, "#STR_OT_DELIVERY_FAILED", 4.5);
			return;
		}

		if (onGround || changeGroundItem)
			OT_NetworkSync.SendNotification(player, dispName + " #STR_OT_PLACED_ON_GROUND", 4.0);
		else if (stacked && !isCurr)
			OT_NetworkSync.SendNotification(player, dispName + " #STR_OT_SOME_ADDED", 3.5);
		else if (!isCurr)
			OT_NetworkSync.SendNotification(player, dispName + " #STR_OT_ADDED_TO_INV", 3.5);

		OT_Logger.LogTrade(playerTag + " bought " + itemCls + " qty=" + qtyMode + " price=" + item.BuyPrice);
	}

	static void HandleSellRPC(PlayerBase player, PlayerIdentity sender, ParamsReadContext ctx)
	{
		int markerIndex = -1;
		int itemId = -1;
		if (!ctx.Read(markerIndex) || !ctx.Read(itemId))
			return;

		OT_CatalogStore catalog;
		OT_MarkerDef marker;
		OT_CatalogItem item;
		if (!ValidateRequest(player, sender, markerIndex, itemId, catalog, marker, item))
			return;

		int now = GetGame().GetTime();
		if (now - player.m_OT_LastSellTime < catalog.Vars.BuySellTimer * 1000.0)
			return;
		player.m_OT_LastSellTime = now;

		if (item.SellPrice < 0)
		{
			OT_NetworkSync.SendNotification(player, "#STR_OT_CANT_SELL", 4.0);
			return;
		}

		string playerTag = player.GetIdentity().GetName() + "(" + player.GetIdentity().GetPlainId() + ")";
		string itemCls = item.ClassName;
		int qtyMode = item.QuantityMode;
		bool sold = false;
		int b1, b2, b3, b4;
		string persistTag = itemCls;

		if (qtyMode == OT_Const.QTY_VEHICLE || qtyMode == OT_Const.QTY_VEHICLE_NO_KEY)
		{
			array<Transport> vehs = null;
			OT_VehicleService.FindVehiclesInSpawnZone(marker, player.GetIdentity().GetId(), player.OT_IsAdmin(), itemCls, vehs);
			if (!vehs || vehs.Count() == 0)
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_VEH_CANT_SELL", 4.5);
				return;
			}
			Transport victim = vehs.Get(0);
			if (victim.GetInventory() && victim.GetInventory().GetCargo() && victim.GetInventory().GetCargo().GetItemCount() > 0)
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_VEH_NOT_EMPTY", 4.5);
				return;
			}
			victim.GetPersistentID(b1, b2, b3, b4);
			persistTag = itemCls + "[" + b1 + "," + b2 + "," + b3 + "," + b4 + "]";
			GetGame().ObjectDelete(victim);
			OT_NetworkSync.PushSellableVehicles(player, marker);
			sold = true;
		}
		else
		{
			ItemBase targetItem = OT_InventoryHelper.FindSellableItem(player, itemCls, qtyMode);
			if (!targetItem)
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_ITEM_NOT_FOUND", 4.0);
				return;
			}
			if (qtyMode == OT_Const.QTY_WEAPON && targetItem.GetInventory() && targetItem.GetInventory().AttachmentCount() > 0)
			{
				OT_NetworkSync.SendNotification(player, "#STR_OT_STRIP_ATTACHMENTS", 4.5);
				return;
			}
			targetItem.GetPersistentID(b1, b2, b3, b4);
			persistTag = itemCls + "[" + b1 + "," + b2 + "," + b3 + "," + b4 + "]";
			sold = OT_InventoryHelper.RemoveSoldItem(targetItem, itemCls, qtyMode);
		}

		if (sold)
		{
			bool payGround = false;
			OT_InventoryHelper.GrantPlayerCurrency(player, catalog, item.SellPrice, payGround);
			OT_Logger.LogTrade(playerTag + " sold " + persistTag + " qty=" + qtyMode + " price=" + item.SellPrice);
			string sMsg = OT_ConfigHelper.GetItemDisplayName(itemCls) + " #STR_OT_SOLD_OK";
			if (payGround)
				sMsg = sMsg + " #STR_OT_PLACED_ON_GROUND";
			OT_NetworkSync.SendNotification(player, sMsg, 3.5);
		}
	}
}
