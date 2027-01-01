class OT_ConfigParser
{
	static string ResolveConfigDirectory()
	{
		if (FileExist(OT_Const.PROFILE_DIR_PRIMARY + OT_Const.FILE_CONFIG))
			return OT_Const.PROFILE_DIR_PRIMARY;

		if (FileExist(OT_Const.PROFILE_DIR_LEGACY + OT_Const.FILE_CONFIG))
		{
			OT_Logger.LogServer("Primary config not found. Using drop-in legacy directory: " + OT_Const.PROFILE_DIR_LEGACY);
			return OT_Const.PROFILE_DIR_LEGACY;
		}

		if (!FileExist(OT_Const.PROFILE_DIR_PRIMARY))
			MakeDirectory(OT_Const.PROFILE_DIR_PRIMARY);

		WriteDefaultConfigs(OT_Const.PROFILE_DIR_PRIMARY);
		return OT_Const.PROFILE_DIR_PRIMARY;
	}

	protected static void WriteFileText(string path, string content)
	{
		FileHandle fh = OpenFile(path, FileMode.WRITE);
		if (fh != 0)
		{
			FPrint(fh, content);
			CloseFile(fh);
		}
	}

	protected static void WriteDefaultConfigs(string dir)
	{
		OT_Logger.LogServer("Creating default OpenTrader config files in " + dir);
		WriteFileText(dir + OT_Const.FILE_VARIABLES, "<BuySellTimer> 0.3\n<VehicleCleanupTimer> 15.0\n<SafezoneTimeout> 30.0\n<SafezoneRemoveAnimals> yes\n<SafezoneRemoveInfected> yes\n<SafezoneRemoveEAI> yes\n<SafezoneShowDebugShape> no\n<TradingDistance> 2.5\n<AutoMapLegacyItems> yes\n<FileEnd>\n");
		WriteFileText(dir + OT_Const.FILE_ADMINS, "// One Steam64 ID per line\n<FileEnd>\n");
		WriteFileText(dir + OT_Const.FILE_CONFIG, "<CurrencyName> #STR_OT_CURRENCY_NAME\n\t<Currency> OT_Banknote_1, 1\n\t<Currency> OT_Banknote_2, 2\n\t<Currency> OT_Banknote_5, 5\n\t<Currency> OT_Banknote_10, 10\n\t<Currency> OT_Banknote_50, 50\n\t<Currency> OT_Banknote_100, 100\n\t<Currency> OT_Banknote_500, 500\n\t<Currency> OT_Banknote_1000, 1000\n\t<Currency> OT_Banknote_2000, 2000\n\t<Currency> OT_Banknote_5000, 5000\n\n<Trader> General Goods\n\t<Category> Supplies\n\t\tApple, *, 2, 1\n\t\tWaterBottle, *, 8, 4\n\t\tBandageDressing, 2, 5, 2\n\t\tOT_Wallet, *, 50, 20\n<FileEnd>\n");
		WriteFileText(dir + OT_Const.FILE_OBJECTS, "// Add <TraderMarker> and <Object> definitions here\n<FileEnd>\n");
		WriteFileText(dir + OT_Const.FILE_VEHICLE_PARTS, "<VehicleParts> OffroadHatchback\n\tSparkPlug\n\tCarBattery\n\tCarRadiator\n\tHeadlightH7\n\tHeadlightH7\n\tHatchbackDoors_CoDriver\n\tHatchbackDoors_Driver\n\tHatchbackHood\n\tHatchbackTrunk\n\tHatchbackWheel\n\tHatchbackWheel\n\tHatchbackWheel\n\tHatchbackWheel\n\tHatchbackWheel\n<FileEnd>\n");
	}

	static bool LoadAll(OT_CatalogStore catalog)
	{
		if (!catalog)
			return false;

		catalog.ClearAll();
		string dir = ResolveConfigDirectory();
		catalog.ActiveConfigDir = dir;

		LoadVariables(dir + OT_Const.FILE_VARIABLES, catalog.Vars);
		LoadAdmins(dir + OT_Const.FILE_ADMINS, catalog);

		array<string> visitedCfg = new array<string>;
		int currentTraderId = -1;
		int currentCatId = -1;
		LoadCatalogFile(dir, OT_Const.FILE_CONFIG, catalog, currentTraderId, currentCatId, visitedCfg, 0);
		catalog.SortCurrenciesAscending();

		array<string> visitedObj = new array<string>;
		OT_MarkerDef activeMarker = null;
		OT_WorldObjectDef activeObj = null;
		LoadObjectsFile(dir, OT_Const.FILE_OBJECTS, catalog, activeMarker, activeObj, visitedObj, 0);

		array<string> visitedParts = new array<string>;
		OT_VehiclePartsDef activeParts = null;
		LoadVehiclePartsFile(dir, OT_Const.FILE_VEHICLE_PARTS, catalog, activeParts, visitedParts, 0);

		catalog.IsLoaded = true;
		OT_Logger.LogServer(string.Format("Loaded config from %1 | Currencies=%2 Traders=%3 Categories=%4 Items=%5 Markers=%6 Objects=%7 VehicleDefs=%8 Admins=%9",
			dir,
			catalog.Currencies.Count(),
			catalog.Traders.Count(),
			catalog.Categories.Count(),
			catalog.Items.Count(),
			catalog.Markers.Count(),
			catalog.WorldObjects.Count(),
			catalog.VehicleParts.Count(),
			catalog.AdminUIDs.Count()));
		return true;
	}

	protected static bool ParseYesNo(string val)
	{
		string low = OT_ConfigHelper.TrimAll(val);
		low.ToLower();
		return (low.Contains("yes") || low == "1" || low == "true");
	}

	protected static void LoadVariables(string filePath, OT_Variables vars)
	{
		FileHandle fh = OpenFile(filePath, FileMode.READ);
		if (fh == 0)
		{
			OT_Logger.LogServer("Variables file not found, using defaults: " + filePath);
			return;
		}

		string line = "";
		int guard = 0;
		while (guard < OT_Const.MAX_PARSE_LINES)
		{
			guard++;
			line = "";
			if (FGets(fh, line) == -1)
				break;

			string clean = OT_ConfigHelper.StripComment(line);
			if (clean == "")
				continue;
			if (clean.Contains("<FileEnd>"))
				break;

			if (clean.Contains("<BuySellTimer>"))
				vars.BuySellTimer = Math.Max(0.05, OT_ConfigHelper.RemoveTag(clean, "<BuySellTimer>").ToFloat());
			else if (clean.Contains("<VehicleCleanupTimer>"))
				vars.VehicleCleanupTimerMinutes = Math.Max(0.0, OT_ConfigHelper.RemoveTag(clean, "<VehicleCleanupTimer>").ToFloat());
			else if (clean.Contains("<SafezoneTimeout>"))
				vars.SafezoneTimeout = Math.Max(0.0, OT_ConfigHelper.RemoveTag(clean, "<SafezoneTimeout>").ToFloat());
			else if (clean.Contains("<SafezoneRemoveAnimals>"))
				vars.SafezoneRemoveAnimals = ParseYesNo(OT_ConfigHelper.RemoveTag(clean, "<SafezoneRemoveAnimals>"));
			else if (clean.Contains("<SafezoneRemoveInfected>"))
				vars.SafezoneRemoveInfected = ParseYesNo(OT_ConfigHelper.RemoveTag(clean, "<SafezoneRemoveInfected>"));
			else if (clean.Contains("<SafezoneRemoveEAI>"))
				vars.SafezoneRemoveEAI = ParseYesNo(OT_ConfigHelper.RemoveTag(clean, "<SafezoneRemoveEAI>"));
			else if (clean.Contains("<SafezoneShowDebugShape>"))
				vars.SafezoneShowDebugShapes = ParseYesNo(OT_ConfigHelper.RemoveTag(clean, "<SafezoneShowDebugShape>"));
			else if (clean.Contains("<TradingDistance>"))
				vars.TradingDistance = Math.Clamp(OT_ConfigHelper.RemoveTag(clean, "<TradingDistance>").ToFloat(), 1.0, 10.0);
			else if (clean.Contains("<AutoMapLegacyItems>"))
				vars.AutoMapLegacyItems = ParseYesNo(OT_ConfigHelper.RemoveTag(clean, "<AutoMapLegacyItems>"));
		}
		CloseFile(fh);
	}

	protected static void LoadAdmins(string filePath, OT_CatalogStore catalog)
	{
		FileHandle fh = OpenFile(filePath, FileMode.READ);
		if (fh == 0)
			return;

		string line = "";
		int guard = 0;
		while (guard < OT_Const.MAX_PARSE_LINES)
		{
			guard++;
			line = "";
			if (FGets(fh, line) == -1)
				break;

			string clean = OT_ConfigHelper.StripComment(line);
			if (clean == "")
				continue;
			if (clean.Contains("<FileEnd>"))
				break;

			if (clean.Length() >= 16 && catalog.AdminUIDs.Find(clean) == -1)
				catalog.AdminUIDs.Insert(clean);
		}
		CloseFile(fh);
	}

	protected static void LoadCatalogFile(string dir, string fileName, OT_CatalogStore catalog, inout int currentTraderId, inout int currentCatId, array<string> visited, int depth)
	{
		if (depth > OT_Const.MAX_INCLUDE_DEPTH)
		{
			OT_Logger.LogServer("ERROR: Include depth exceeded for " + fileName);
			return;
		}
		string key = fileName;
		key.ToLower();
		if (visited.Find(key) != -1)
		{
			OT_Logger.LogServer("WARNING: Skipping circular <OpenFile> reference: " + fileName);
			return;
		}
		visited.Insert(key);

		string fullPath = dir + fileName;
		FileHandle fh = OpenFile(fullPath, FileMode.READ);
		if (fh == 0)
		{
			OT_Logger.LogServer("ERROR: Cannot open catalog file: " + fullPath);
			return;
		}

		string line = "";
		int guard = 0;
		while (guard < OT_Const.MAX_PARSE_LINES)
		{
			guard++;
			line = "";
			if (FGets(fh, line) == -1)
				break;

			string clean = OT_ConfigHelper.StripComment(line);
			if (clean == "")
				continue;
			if (clean.Contains("<FileEnd>"))
				break;

			if (clean.Contains("<OpenFile>"))
			{
				string inc = OT_ConfigHelper.RemoveTag(clean, "<OpenFile>");
				if (inc != "")
					LoadCatalogFile(dir, inc, catalog, currentTraderId, currentCatId, visited, depth + 1);
				continue;
			}

			if (clean.Contains("<CurrencyName>"))
			{
				string cname = OT_ConfigHelper.RemoveTag(clean, "<CurrencyName>");
				if (catalog.Vars.AutoMapLegacyItems && cname == "#tm_ruble")
					cname = "#STR_OT_CURRENCY_NAME";
				catalog.CurrencyDisplayName = cname;
				continue;
			}

			if (clean.Contains("<Currency>"))
			{
				string cbody = OT_ConfigHelper.RemoveTag(clean, "<Currency>");
				TStringArray cparts = new TStringArray;
				cbody.Split(",", cparts);
				if (cparts.Count() >= 2)
				{
					string cCls = OT_ConfigHelper.ResolveLegacyClassname(OT_ConfigHelper.TrimAll(cparts.Get(0)), catalog.Vars.AutoMapLegacyItems);
					int cVal = OT_ConfigHelper.TrimAll(cparts.Get(1)).ToInt();
					if (cCls != "" && cVal > 0)
					{
						if (catalog.IsCurrencyClass(cCls))
						{
							OT_Logger.LogServer("WARNING: Skipping duplicate currency definition for '" + cCls + "'");
						}
						else
						{
							catalog.Currencies.Insert(new OT_CurrencyDef(cCls, cVal));
						}
					}
				}
				continue;
			}

			if (clean.Contains("<Trader>"))
			{
				string tName = OT_ConfigHelper.RemoveTag(clean, "<Trader>");
				int existingTid = -1;
				string tNameLow = tName;
				tNameLow.ToLower();
				for (int ti = 0; ti < catalog.Traders.Count(); ti++)
				{
					string exName = catalog.Traders.Get(ti).Name;
					exName.ToLower();
					if (exName == tNameLow)
					{
						existingTid = catalog.Traders.Get(ti).TraderId;
						break;
					}
				}
				if (existingTid >= 0)
				{
					currentTraderId = existingTid;
				}
				else
				{
					currentTraderId = catalog.Traders.Count();
					catalog.Traders.Insert(new OT_TraderDef(currentTraderId, tName));
				}
				currentCatId = -1;
				continue;
			}

			if (clean.Contains("<Category>"))
			{
				if (currentTraderId < 0)
					continue;
				string catName = OT_ConfigHelper.RemoveTag(clean, "<Category>");
				currentCatId = catalog.Categories.Count();
				catalog.Categories.Insert(new OT_CategoryDef(currentCatId, currentTraderId, catName));
				continue;
			}

			if (currentTraderId >= 0 && currentCatId >= 0 && clean.Contains(","))
			{
				TStringArray parts = new TStringArray;
				clean.Split(",", parts);
				if (parts.Count() >= 4)
				{
					string itemCls = OT_ConfigHelper.ResolveLegacyClassname(OT_ConfigHelper.TrimAll(parts.Get(0)), catalog.Vars.AutoMapLegacyItems);
					int qtyMode = OT_ConfigHelper.ParseQuantityToken(parts.Get(1));
					int buyPrice = OT_ConfigHelper.TrimAll(parts.Get(2)).ToInt();
					int sellPrice = OT_ConfigHelper.TrimAll(parts.Get(3)).ToInt();
					if (itemCls != "")
					{
						int newId = catalog.Items.Count();
						catalog.Items.Insert(new OT_CatalogItem(newId, currentTraderId, currentCatId, itemCls, qtyMode, buyPrice, sellPrice));
					}
				}
			}
		}
		CloseFile(fh);
	}

	protected static void LoadObjectsFile(string dir, string fileName, OT_CatalogStore catalog, inout OT_MarkerDef activeMarker, inout OT_WorldObjectDef activeObj, array<string> visited, int depth)
	{
		if (depth > OT_Const.MAX_INCLUDE_DEPTH)
		{
			OT_Logger.LogServer("ERROR: Include depth exceeded for " + fileName);
			return;
		}
		string key = fileName;
		key.ToLower();
		if (visited.Find(key) != -1)
		{
			OT_Logger.LogServer("WARNING: Skipping circular <OpenFile> reference: " + fileName);
			return;
		}
		visited.Insert(key);

		string fullPath = dir + fileName;
		FileHandle fh = OpenFile(fullPath, FileMode.READ);
		if (fh == 0)
		{
			OT_Logger.LogServer("WARNING: Cannot open objects file: " + fullPath);
			return;
		}

		string line = "";
		int guard = 0;
		while (guard < OT_Const.MAX_PARSE_LINES)
		{
			guard++;
			line = "";
			if (FGets(fh, line) == -1)
				break;

			string clean = OT_ConfigHelper.StripComment(line);
			if (clean == "")
				continue;
			if (clean.Contains("<FileEnd>"))
				break;

			if (clean.Contains("<OpenFile>"))
			{
				string inc = OT_ConfigHelper.RemoveTag(clean, "<OpenFile>");
				if (inc != "")
					LoadObjectsFile(dir, inc, catalog, activeMarker, activeObj, visited, depth + 1);
				continue;
			}

			if (clean.Contains("<TraderMarker>"))
			{
				activeMarker = new OT_MarkerDef();
				activeMarker.MarkerIndex = catalog.Markers.Count();
				activeMarker.TraderId = OT_ConfigHelper.RemoveTag(clean, "<TraderMarker>").ToInt();
				catalog.Markers.Insert(activeMarker);
				activeObj = null;
				continue;
			}

			if (clean.Contains("<TraderMarkerPosition>") && activeMarker)
			{
				activeMarker.Position = OT_ConfigHelper.ParseVector(OT_ConfigHelper.RemoveTag(clean, "<TraderMarkerPosition>"));
				continue;
			}

			if (clean.Contains("<TraderMarkerSafezone>") && activeMarker)
			{
				activeMarker.SafezoneRadius = OT_ConfigHelper.RemoveTag(clean, "<TraderMarkerSafezone>").ToInt();
				continue;
			}

			if (clean.Contains("<VehicleSpawn>") && activeMarker)
			{
				activeMarker.VehicleSpawn = OT_ConfigHelper.ParseVector(OT_ConfigHelper.RemoveTag(clean, "<VehicleSpawn>"));
				continue;
			}

			if (clean.Contains("<VehicleSpawnOri>") && activeMarker)
			{
				activeMarker.VehicleSpawnOri = OT_ConfigHelper.ParseVector(OT_ConfigHelper.RemoveTag(clean, "<VehicleSpawnOri>"));
				continue;
			}

			if (clean.Contains("<Object>"))
			{
				string objCls = OT_ConfigHelper.ResolveLegacyClassname(OT_ConfigHelper.RemoveTag(clean, "<Object>"), catalog.Vars.AutoMapLegacyItems);
				activeObj = new OT_WorldObjectDef();
				activeObj.ClassName = objCls;
				if (activeMarker)
					activeObj.MarkerIndex = activeMarker.MarkerIndex;
				catalog.WorldObjects.Insert(activeObj);
				continue;
			}

			if (clean.Contains("<ObjectPosition>") && activeObj)
			{
				vector objPos = OT_ConfigHelper.ParseVector(OT_ConfigHelper.RemoveTag(clean, "<ObjectPosition>"));
				activeObj.Position = objPos;
				if (activeObj.MarkerIndex >= 0 && activeMarker)
				{
					float linkRadius = Math.Max(3.0, catalog.Vars.TradingDistance + 1.0);
					if (vector.Distance(objPos, activeMarker.Position) > linkRadius)
						activeObj.MarkerIndex = -1;
					// Consume activeMarker after linking the first object following <TraderMarker>
					activeMarker = null;
				}
				continue;
			}

			if (clean.Contains("<ObjectOrientation>") && activeObj)
			{
				activeObj.Orientation = OT_ConfigHelper.ParseVector(OT_ConfigHelper.RemoveTag(clean, "<ObjectOrientation>"));
				continue;
			}

			if (clean.Contains("<ObjectAttachment>") && activeObj)
			{
				string att = OT_ConfigHelper.RemoveTag(clean, "<ObjectAttachment>");
				if (att == "NPC_DUMMY")
				{
					catalog.AddUniqueDummyClass(activeObj.ClassName);
				}
				else if (att != "")
				{
					activeObj.Attachments.Insert(OT_ConfigHelper.ResolveLegacyClassname(att, catalog.Vars.AutoMapLegacyItems));
				}
				continue;
			}
		}
		CloseFile(fh);
	}

	protected static void LoadVehiclePartsFile(string dir, string fileName, OT_CatalogStore catalog, inout OT_VehiclePartsDef activeParts, array<string> visited, int depth)
	{
		if (depth > OT_Const.MAX_INCLUDE_DEPTH)
		{
			OT_Logger.LogServer("ERROR: Include depth exceeded for " + fileName);
			return;
		}
		string key = fileName;
		key.ToLower();
		if (visited.Find(key) != -1)
		{
			OT_Logger.LogServer("WARNING: Skipping circular <OpenFile> reference: " + fileName);
			return;
		}
		visited.Insert(key);

		string fullPath = dir + fileName;
		FileHandle fh = OpenFile(fullPath, FileMode.READ);
		if (fh == 0)
		{
			OT_Logger.LogServer("WARNING: Cannot open vehicle parts file: " + fullPath);
			return;
		}

		string line = "";
		int guard = 0;
		while (guard < OT_Const.MAX_PARSE_LINES)
		{
			guard++;
			line = "";
			if (FGets(fh, line) == -1)
				break;

			string clean = OT_ConfigHelper.StripComment(line);
			if (clean == "")
				continue;
			if (clean.Contains("<FileEnd>"))
				break;

			if (clean.Contains("<OpenFile>"))
			{
				string inc = OT_ConfigHelper.RemoveTag(clean, "<OpenFile>");
				if (inc != "")
					LoadVehiclePartsFile(dir, inc, catalog, activeParts, visited, depth + 1);
				continue;
			}

			if (clean.Contains("<VehicleParts>"))
			{
				string vCls = OT_ConfigHelper.ResolveLegacyClassname(OT_ConfigHelper.RemoveTag(clean, "<VehicleParts>"), catalog.Vars.AutoMapLegacyItems);
				if (vCls != "")
				{
					OT_VehiclePartsDef existingVp = catalog.GetVehicleParts(vCls);
					if (existingVp)
					{
						activeParts = existingVp;
						activeParts.Parts.Clear();
					}
					else
					{
						activeParts = new OT_VehiclePartsDef(vCls);
						catalog.VehicleParts.Insert(activeParts);
					}
				}
				continue;
			}

			if (activeParts && clean != "")
			{
				activeParts.Parts.Insert(OT_ConfigHelper.ResolveLegacyClassname(clean, catalog.Vars.AutoMapLegacyItems));
			}
		}
		CloseFile(fh);
	}
}
