class OT_NetworkSync
{
	static void SendNotification(PlayerBase player, string message, float duration = 4.0, bool isExitSafezone = false)
	{
		if (!GetGame().IsServer() || !player || !player.GetIdentity())
			return;
		ScriptRPC rpc = new ScriptRPC();
		rpc.Write(message);
		rpc.Write(duration);
		rpc.Write(isExitSafezone);
		rpc.Send(player, EOpenTraderRPC.RPC_OT_NOTIFY, true, player.GetIdentity());
	}

	static void SendSafeZoneState(PlayerBase player, bool inSafeZone, float exitCountdown)
	{
		if (!GetGame().IsServer() || !player || !player.GetIdentity())
			return;
		ScriptRPC rpc = new ScriptRPC();
		rpc.Write(inSafeZone);
		rpc.Write(exitCountdown);
		rpc.Send(player, EOpenTraderRPC.RPC_OT_SAFEZONE_STATE, true, player.GetIdentity());
	}

	static void SendCatalogToPlayer(PlayerBase player, OT_CatalogStore catalog)
	{
		if (!GetGame().IsServer() || !player || !player.GetIdentity() || !catalog || !catalog.IsLoaded)
			return;

		PlayerIdentity ident = player.GetIdentity();
		string plainId = ident.GetPlainId();
		bool isAdmin = catalog.IsAdminUID(plainId);
		player.OT_SetAdmin(isAdmin);

		int totalRpcs = 0;

		// 1. Header / reset
		ScriptRPC beginRpc = new ScriptRPC();
		beginRpc.Write(catalog.CurrencyDisplayName);
		beginRpc.Write(catalog.Vars.BuySellTimer);
		beginRpc.Write(catalog.Vars.TradingDistance);
		beginRpc.Write(catalog.Vars.SafezoneTimeout);
		beginRpc.Write(isAdmin);
		beginRpc.Send(player, EOpenTraderRPC.RPC_OT_SYNC_BEGIN, true, ident);
		totalRpcs++;

		// 2. Currencies
		int ci = 0;
		while (ci < catalog.Currencies.Count())
		{
			array<string> cNames = new array<string>;
			array<int> cVals = new array<int>;
			int cBytes = 16;
			while (ci < catalog.Currencies.Count() && cNames.Count() < 16)
			{
				OT_CurrencyDef cd = catalog.Currencies.Get(ci);
				int est = cd.ClassName.Length() + 8;
				if (cNames.Count() > 0 && cBytes + est > OT_Const.MAX_RPC_BYTE_BUDGET)
					break;
				cNames.Insert(cd.ClassName);
				cVals.Insert(cd.Value);
				cBytes += est;
				ci++;
			}
			ScriptRPC cRpc = new ScriptRPC();
			cRpc.Write(cNames);
			cRpc.Write(cVals);
			cRpc.Send(player, EOpenTraderRPC.RPC_OT_SYNC_CURRENCIES, true, ident);
			totalRpcs++;
		}

		// 3. Traders
		int ti = 0;
		while (ti < catalog.Traders.Count())
		{
			array<int> tIds = new array<int>;
			array<string> tNames = new array<string>;
			int tBytes = 16;
			while (ti < catalog.Traders.Count() && tIds.Count() < 20)
			{
				OT_TraderDef td = catalog.Traders.Get(ti);
				int tEst = td.Name.Length() + 8;
				if (tIds.Count() > 0 && tBytes + tEst > OT_Const.MAX_RPC_BYTE_BUDGET)
					break;
				tIds.Insert(td.TraderId);
				tNames.Insert(td.Name);
				tBytes += tEst;
				ti++;
			}
			ScriptRPC tRpc = new ScriptRPC();
			tRpc.Write(tIds);
			tRpc.Write(tNames);
			tRpc.Send(player, EOpenTraderRPC.RPC_OT_SYNC_TRADERS, true, ident);
			totalRpcs++;
		}

		// 4. Categories
		int ki = 0;
		while (ki < catalog.Categories.Count())
		{
			array<int> kIds = new array<int>;
			array<int> kTraders = new array<int>;
			array<string> kNames = new array<string>;
			int kBytes = 16;
			while (ki < catalog.Categories.Count() && kIds.Count() < 18)
			{
				OT_CategoryDef cat = catalog.Categories.Get(ki);
				int kEst = cat.Name.Length() + 12;
				if (kIds.Count() > 0 && kBytes + kEst > OT_Const.MAX_RPC_BYTE_BUDGET)
					break;
				kIds.Insert(cat.CategoryId);
				kTraders.Insert(cat.TraderId);
				kNames.Insert(cat.Name);
				kBytes += kEst;
				ki++;
			}
			ScriptRPC kRpc = new ScriptRPC();
			kRpc.Write(kIds);
			kRpc.Write(kTraders);
			kRpc.Write(kNames);
			kRpc.Send(player, EOpenTraderRPC.RPC_OT_SYNC_CATEGORIES, true, ident);
			totalRpcs++;
		}

		// 5. Dummy classes
		int di = 0;
		while (di < catalog.DummyClasses.Count())
		{
			array<string> dClasses = new array<string>;
			int dBytes = 16;
			while (di < catalog.DummyClasses.Count() && dClasses.Count() < 16)
			{
				string dc = catalog.DummyClasses.Get(di);
				int dEst = dc.Length() + 4;
				if (dClasses.Count() > 0 && dBytes + dEst > OT_Const.MAX_RPC_BYTE_BUDGET)
					break;
				dClasses.Insert(dc);
				dBytes += dEst;
				di++;
			}
			ScriptRPC dRpc = new ScriptRPC();
			dRpc.Write(dClasses);
			dRpc.Send(player, EOpenTraderRPC.RPC_OT_SYNC_DUMMIES, true, ident);
			totalRpcs++;
		}

		// 6. Markers
		int mi = 0;
		while (mi < catalog.Markers.Count())
		{
			array<int> mTraderIds = new array<int>;
			array<vector> mPos = new array<vector>;
			array<int> mSz = new array<int>;
			array<vector> mVs = new array<vector>;
			array<vector> mVo = new array<vector>;
			int end = mi + OT_Const.MAX_MARKERS_PER_CHUNK;
			if (end > catalog.Markers.Count())
				end = catalog.Markers.Count();
			for (; mi < end; mi++)
			{
				OT_MarkerDef m = catalog.Markers.Get(mi);
				mTraderIds.Insert(m.TraderId);
				mPos.Insert(m.Position);
				mSz.Insert(m.SafezoneRadius);
				mVs.Insert(m.VehicleSpawn);
				mVo.Insert(m.VehicleSpawnOri);
			}
			ScriptRPC mRpc = new ScriptRPC();
			mRpc.Write(mTraderIds);
			mRpc.Write(mPos);
			mRpc.Write(mSz);
			mRpc.Write(mVs);
			mRpc.Write(mVo);
			mRpc.Send(player, EOpenTraderRPC.RPC_OT_SYNC_MARKERS, true, ident);
			totalRpcs++;
		}

		// 7. Catalog items
		int ii = 0;
		while (ii < catalog.Items.Count())
		{
			array<int> iIds = new array<int>;
			array<int> iTraders = new array<int>;
			array<int> iCats = new array<int>;
			array<string> iClasses = new array<string>;
			array<int> iQtys = new array<int>;
			array<int> iBuys = new array<int>;
			array<int> iSells = new array<int>;
			int iBytes = 32;
			while (ii < catalog.Items.Count() && iIds.Count() < OT_Const.MAX_ITEMS_PER_CHUNK)
			{
				OT_CatalogItem it = catalog.Items.Get(ii);
				int iEst = it.ClassName.Length() + 28;
				if (iIds.Count() > 0 && iBytes + iEst > OT_Const.MAX_RPC_BYTE_BUDGET)
					break;
				iIds.Insert(it.ItemId);
				iTraders.Insert(it.TraderId);
				iCats.Insert(it.CategoryId);
				iClasses.Insert(it.ClassName);
				iQtys.Insert(it.QuantityMode);
				iBuys.Insert(it.BuyPrice);
				iSells.Insert(it.SellPrice);
				iBytes += iEst;
				ii++;
			}
			ScriptRPC iRpc = new ScriptRPC();
			iRpc.Write(iIds);
			iRpc.Write(iTraders);
			iRpc.Write(iCats);
			iRpc.Write(iClasses);
			iRpc.Write(iQtys);
			iRpc.Write(iBuys);
			iRpc.Write(iSells);
			iRpc.Send(player, EOpenTraderRPC.RPC_OT_SYNC_ITEMS, true, ident);
			totalRpcs++;
		}

		// 8. Complete marker
		ScriptRPC doneRpc = new ScriptRPC();
		doneRpc.Write(true);
		doneRpc.Send(player, EOpenTraderRPC.RPC_OT_SYNC_COMPLETE, true, ident);
		totalRpcs++;

		player.OT_SetSynced(true);
		OT_Logger.LogServer("Synced " + catalog.Items.Count() + " items in " + totalRpcs + " RPCs to " + ident.GetName());
	}

	static void PushSellableVehicles(PlayerBase player, OT_MarkerDef marker)
	{
		if (!GetGame().IsServer() || !player || !player.GetIdentity())
			return;

		array<string> classes = new array<string>;
		if (marker && marker.VehicleSpawn != vector.Zero)
		{
			array<Transport> vehs = null;
			OT_VehicleService.FindVehiclesInSpawnZone(marker, player.GetIdentity().GetId(), player.OT_IsAdmin(), "", vehs);
			if (vehs)
			{
				for (int i = 0; i < vehs.Count(); i++)
				{
					string vt = vehs.Get(i).GetType();
					vt.ToLower();
					if (classes.Find(vt) == -1)
						classes.Insert(vt);
				}
			}
		}

		ScriptRPC resp = new ScriptRPC();
		resp.Write(classes);
		resp.Send(player, EOpenTraderRPC.RPC_OT_SELLABLE_VEHICLES, true, player.GetIdentity());
	}

	static void HandleQuerySellableVehicles(PlayerBase player, PlayerIdentity sender, ParamsReadContext ctx)
	{
		if (!GetGame().IsServer() || !player || !player.GetIdentity())
			return;
		if (!sender || sender.GetId() != player.GetIdentity().GetId())
			return;

		int markerIndex = -1;
		if (!ctx.Read(markerIndex))
			return;

		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return;
		OT_CatalogStore catalog = game.OT_GetCatalog();
		OT_MarkerDef marker = catalog.GetMarkerByIndex(markerIndex);
		PushSellableVehicles(player, marker);
	}

	static void HandleClientRPC(PlayerBase player, int rpcType, ParamsReadContext ctx)
	{
		DayZGame game = DayZGame.Cast(GetGame());
		if (!game)
			return;
		OT_CatalogStore catalog = game.OT_GetCatalog();

		switch (rpcType)
		{
			case EOpenTraderRPC.RPC_OT_SYNC_BEGIN:
			{
				catalog.ClearSyncedData();
				player.OT_SetSynced(false);
				string cName;
				float bsTimer, tDist, szTimeout;
				bool isAdmin;
				if (!ctx.Read(cName) || !ctx.Read(bsTimer) || !ctx.Read(tDist) || !ctx.Read(szTimeout) || !ctx.Read(isAdmin))
					return;
				catalog.CurrencyDisplayName = cName;
				catalog.Vars.BuySellTimer = bsTimer;
				catalog.Vars.TradingDistance = tDist;
				catalog.Vars.SafezoneTimeout = szTimeout;
				player.OT_SetAdmin(isAdmin);
				return;
			}
			case EOpenTraderRPC.RPC_OT_SYNC_CURRENCIES:
			{
				array<string> cNames = null;
				array<int> cVals = null;
				if (!ctx.Read(cNames) || !ctx.Read(cVals) || !cNames || !cVals)
					return;
				int cc = Math.Min(cNames.Count(), cVals.Count());
				for (int ci = 0; ci < cc; ci++)
					catalog.Currencies.Insert(new OT_CurrencyDef(cNames.Get(ci), cVals.Get(ci)));
				return;
			}
			case EOpenTraderRPC.RPC_OT_SYNC_TRADERS:
			{
				array<int> tIds = null;
				array<string> tNames = null;
				if (!ctx.Read(tIds) || !ctx.Read(tNames) || !tIds || !tNames)
					return;
				int tc = Math.Min(tIds.Count(), tNames.Count());
				for (int ti = 0; ti < tc; ti++)
					catalog.Traders.Insert(new OT_TraderDef(tIds.Get(ti), tNames.Get(ti)));
				return;
			}
			case EOpenTraderRPC.RPC_OT_SYNC_CATEGORIES:
			{
				array<int> kIds = null;
				array<int> kTraders = null;
				array<string> kNames = null;
				if (!ctx.Read(kIds) || !ctx.Read(kTraders) || !ctx.Read(kNames) || !kIds || !kTraders || !kNames)
					return;
				int kc = Math.Min(kIds.Count(), Math.Min(kTraders.Count(), kNames.Count()));
				for (int ki = 0; ki < kc; ki++)
					catalog.Categories.Insert(new OT_CategoryDef(kIds.Get(ki), kTraders.Get(ki), kNames.Get(ki)));
				return;
			}
			case EOpenTraderRPC.RPC_OT_SYNC_DUMMIES:
			{
				array<string> dummies = null;
				if (!ctx.Read(dummies) || !dummies)
					return;
				for (int di = 0; di < dummies.Count(); di++)
					catalog.AddUniqueDummyClass(dummies.Get(di));
				return;
			}
			case EOpenTraderRPC.RPC_OT_SYNC_MARKERS:
			{
				array<int> mTraders = null;
				array<vector> mPos = null;
				array<int> mSz = null;
				array<vector> mVs = null;
				array<vector> mVo = null;
				if (!ctx.Read(mTraders) || !ctx.Read(mPos) || !ctx.Read(mSz) || !ctx.Read(mVs) || !ctx.Read(mVo) || !mTraders || !mPos || !mSz || !mVs || !mVo)
					return;
				int mc = Math.Min(mTraders.Count(), Math.Min(mPos.Count(), Math.Min(mSz.Count(), Math.Min(mVs.Count(), mVo.Count()))));
				for (int mi = 0; mi < mc; mi++)
				{
					OT_MarkerDef m = new OT_MarkerDef();
					m.MarkerIndex = catalog.Markers.Count();
					m.TraderId = mTraders.Get(mi);
					m.Position = mPos.Get(mi);
					m.SafezoneRadius = mSz.Get(mi);
					m.VehicleSpawn = mVs.Get(mi);
					m.VehicleSpawnOri = mVo.Get(mi);
					catalog.Markers.Insert(m);
				}
				return;
			}
			case EOpenTraderRPC.RPC_OT_SYNC_ITEMS:
			{
				array<int> iIds = null;
				array<int> iTraders = null;
				array<int> iCats = null;
				array<string> iClasses = null;
				array<int> iQtys = null;
				array<int> iBuys = null;
				array<int> iSells = null;
				if (!ctx.Read(iIds) || !ctx.Read(iTraders) || !ctx.Read(iCats) || !ctx.Read(iClasses) || !ctx.Read(iQtys) || !ctx.Read(iBuys) || !ctx.Read(iSells) || !iIds || !iTraders || !iCats || !iClasses || !iQtys || !iBuys || !iSells)
					return;
				int ic = iIds.Count();
				ic = Math.Min(ic, Math.Min(iTraders.Count(), Math.Min(iCats.Count(), iClasses.Count())));
				ic = Math.Min(ic, Math.Min(iQtys.Count(), Math.Min(iBuys.Count(), iSells.Count())));
				for (int ii = 0; ii < ic; ii++)
					catalog.Items.Insert(new OT_CatalogItem(iIds.Get(ii), iTraders.Get(ii), iCats.Get(ii), iClasses.Get(ii), iQtys.Get(ii), iBuys.Get(ii), iSells.Get(ii)));
				return;
			}
			case EOpenTraderRPC.RPC_OT_SYNC_COMPLETE:
			{
				catalog.IsLoaded = true;
				player.OT_SetSynced(true);
				return;
			}
			case EOpenTraderRPC.RPC_OT_BUY_RESULT:
			{
				bool keepOpen = true;
				if (!ctx.Read(keepOpen))
					return;
				if (!keepOpen && player.m_OT_ActiveMenu)
					player.m_OT_ActiveMenu.Close();
				return;
			}
			case EOpenTraderRPC.RPC_OT_NOTIFY:
			{
				string msg;
				float dur;
				bool isExit;
				if (!ctx.Read(msg) || !ctx.Read(dur) || !ctx.Read(isExit))
					return;
				OT_NotificationManager.GetInstance().AddMessage(msg, dur, isExit);
				return;
			}
			case EOpenTraderRPC.RPC_OT_SAFEZONE_STATE:
			{
				bool inSz;
				float countdown;
				if (!ctx.Read(inSz) || !ctx.Read(countdown))
					return;
				if (inSz)
				{
					OT_NotificationManager.GetInstance().ClearExitCountdown();
					OT_NotificationManager.GetInstance().SetSafeZoneHUD(true, 0.0);
				}
				else if (countdown > 0.0)
				{
					OT_NotificationManager.GetInstance().SetSafeZoneHUD(false, countdown);
					OT_NotificationManager.GetInstance().AddMessage("", countdown, true);
				}
				else
				{
					OT_NotificationManager.GetInstance().SetSafeZoneHUD(false, 0.0);
				}
				return;
			}
			case EOpenTraderRPC.RPC_OT_SELLABLE_VEHICLES:
			{
				array<string> sellVehs = null;
				if (!ctx.Read(sellVehs) || !sellVehs)
					return;
				if (player.m_OT_ActiveMenu)
					player.m_OT_ActiveMenu.OT_SetSellableVehicles(sellVehs);
				return;
			}
		}
	}
}
