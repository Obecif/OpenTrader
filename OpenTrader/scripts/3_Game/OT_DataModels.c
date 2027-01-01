class OT_CurrencyDef
{
	string ClassName;
	int Value;

	void OT_CurrencyDef(string cls = "", int val = 0)
	{
		ClassName = cls;
		Value = val;
	}
}

class OT_TraderDef
{
	int TraderId;
	string Name;

	void OT_TraderDef(int id = -1, string name = "")
	{
		TraderId = id;
		Name = name;
	}
}

class OT_CategoryDef
{
	int CategoryId;
	int TraderId;
	string Name;

	void OT_CategoryDef(int catId = -1, int traderId = -1, string name = "")
	{
		CategoryId = catId;
		TraderId = traderId;
		Name = name;
	}
}

class OT_CatalogItem
{
	int ItemId;
	int TraderId;
	int CategoryId;
	string ClassName;
	int QuantityMode;
	int BuyPrice;
	int SellPrice;

	void OT_CatalogItem(int id = -1, int traderId = -1, int catId = -1, string cls = "", int qty = -1, int buy = -1, int sell = -1)
	{
		ItemId = id;
		TraderId = traderId;
		CategoryId = catId;
		ClassName = cls;
		QuantityMode = qty;
		BuyPrice = buy;
		SellPrice = sell;
	}
}

class OT_MarkerDef
{
	int MarkerIndex;
	int TraderId;
	vector Position;
	int SafezoneRadius;
	vector VehicleSpawn;
	vector VehicleSpawnOri;

	void OT_MarkerDef()
	{
		MarkerIndex = -1;
		TraderId = -1;
		Position = vector.Zero;
		SafezoneRadius = 0;
		VehicleSpawn = vector.Zero;
		VehicleSpawnOri = vector.Zero;
	}
}

class OT_WorldObjectDef
{
	int MarkerIndex;
	string ClassName;
	vector Position;
	vector Orientation;
	ref array<string> Attachments;

	void OT_WorldObjectDef()
	{
		MarkerIndex = -1;
		ClassName = "";
		Position = vector.Zero;
		Orientation = vector.Zero;
		Attachments = new array<string>;
	}
}

class OT_VehiclePartsDef
{
	string VehicleClass;
	ref array<string> Parts;

	void OT_VehiclePartsDef(string cls = "")
	{
		VehicleClass = cls;
		Parts = new array<string>;
	}
}

class OT_Variables
{
	float BuySellTimer;
	float VehicleCleanupTimerMinutes;
	float SafezoneTimeout;
	bool SafezoneRemoveAnimals;
	bool SafezoneRemoveInfected;
	bool SafezoneRemoveEAI;
	bool SafezoneShowDebugShapes;
	float TradingDistance;
	bool AutoMapLegacyItems;

	void OT_Variables()
	{
		BuySellTimer = OT_Const.DEFAULT_BUY_SELL_TIMER;
		VehicleCleanupTimerMinutes = OT_Const.DEFAULT_VEH_CLEANUP_MIN;
		SafezoneTimeout = OT_Const.DEFAULT_SAFEZONE_TIMEOUT;
		SafezoneRemoveAnimals = true;
		SafezoneRemoveInfected = true;
		SafezoneRemoveEAI = true;
		SafezoneShowDebugShapes = false;
		TradingDistance = OT_Const.DEFAULT_TRADE_DISTANCE;
		AutoMapLegacyItems = true;
	}
}

class OT_CatalogStore
{
	bool IsLoaded;
	string ActiveConfigDir;
	string CurrencyDisplayName;
	ref OT_Variables Vars;

	ref array<ref OT_CurrencyDef> Currencies;
	ref array<ref OT_TraderDef> Traders;
	ref array<ref OT_CategoryDef> Categories;
	ref array<ref OT_CatalogItem> Items;
	ref array<ref OT_MarkerDef> Markers;
	ref array<ref OT_WorldObjectDef> WorldObjects;
	ref array<ref OT_VehiclePartsDef> VehicleParts;
	ref array<string> DummyClasses;
	ref array<string> AdminUIDs;

	void OT_CatalogStore()
	{
		IsLoaded = false;
		ActiveConfigDir = OT_Const.PROFILE_DIR_PRIMARY;
		CurrencyDisplayName = "#STR_OT_CURRENCY_NAME";
		Vars = new OT_Variables();
		Currencies = new array<ref OT_CurrencyDef>;
		Traders = new array<ref OT_TraderDef>;
		Categories = new array<ref OT_CategoryDef>;
		Items = new array<ref OT_CatalogItem>;
		Markers = new array<ref OT_MarkerDef>;
		WorldObjects = new array<ref OT_WorldObjectDef>;
		VehicleParts = new array<ref OT_VehiclePartsDef>;
		DummyClasses = new array<string>;
		AdminUIDs = new array<string>;
	}

	void ClearSyncedData()
	{
		IsLoaded = false;
		CurrencyDisplayName = "#STR_OT_CURRENCY_NAME";
		Currencies.Clear();
		Traders.Clear();
		Categories.Clear();
		Items.Clear();
		Markers.Clear();
		DummyClasses.Clear();
	}

	void ClearAll()
	{
		ClearSyncedData();
		WorldObjects.Clear();
		VehicleParts.Clear();
		AdminUIDs.Clear();
		Vars = new OT_Variables();
	}

	void SortCurrenciesAscending()
	{
		int count = Currencies.Count();
		for (int i = 0; i < count - 1; i++)
		{
			for (int j = i + 1; j < count; j++)
			{
				if (Currencies.Get(j).Value < Currencies.Get(i).Value)
				{
					OT_CurrencyDef tmp = Currencies.Get(i);
					Currencies.Set(i, Currencies.Get(j));
					Currencies.Set(j, tmp);
				}
			}
		}
	}

	bool IsCurrencyClass(string cls)
	{
		if (cls == "")
			return false;
		string lower = cls;
		lower.ToLower();
		for (int i = 0; i < Currencies.Count(); i++)
		{
			string c = Currencies.Get(i).ClassName;
			c.ToLower();
			if (c == lower)
				return true;
		}
		return false;
	}

	OT_TraderDef GetTraderById(int traderId)
	{
		for (int i = 0; i < Traders.Count(); i++)
		{
			OT_TraderDef td = Traders.Get(i);
			if (td && td.TraderId == traderId)
				return td;
		}
		return null;
	}

	OT_MarkerDef GetMarkerByIndex(int markerIndex)
	{
		if (markerIndex < 0 || markerIndex >= Markers.Count())
			return null;
		return Markers.Get(markerIndex);
	}

	void GetCategoriesForTrader(int traderId, out array<ref OT_CategoryDef> outCats)
	{
		if (!outCats)
			outCats = new array<ref OT_CategoryDef>;
		outCats.Clear();
		for (int i = 0; i < Categories.Count(); i++)
		{
			OT_CategoryDef cat = Categories.Get(i);
			if (cat && cat.TraderId == traderId)
				outCats.Insert(cat);
		}
	}

	void GetItemsForTraderAndCategory(int traderId, int catId, out array<ref OT_CatalogItem> outItems)
	{
		if (!outItems)
			outItems = new array<ref OT_CatalogItem>;
		outItems.Clear();
		for (int i = 0; i < Items.Count(); i++)
		{
			OT_CatalogItem it = Items.Get(i);
			if (it && it.TraderId == traderId && it.CategoryId == catId)
				outItems.Insert(it);
		}
	}

	OT_CatalogItem GetItemById(int itemId)
	{
		if (itemId < 0 || itemId >= Items.Count())
			return null;
		return Items.Get(itemId);
	}

	OT_VehiclePartsDef GetVehicleParts(string vehicleClass)
	{
		string lower = vehicleClass;
		lower.ToLower();
		for (int i = 0; i < VehicleParts.Count(); i++)
		{
			OT_VehiclePartsDef def = VehicleParts.Get(i);
			if (!def)
				continue;
			string dLower = def.VehicleClass;
			dLower.ToLower();
			if (dLower == lower)
				return def;
		}
		return null;
	}

	bool IsAdminUID(string plainId)
	{
		if (plainId == "")
			return false;
		return (AdminUIDs.Find(plainId) != -1);
	}

	bool IsDummyClass(string cls)
	{
		if (cls == "")
			return false;
		string lower = cls;
		lower.ToLower();
		for (int i = 0; i < DummyClasses.Count(); i++)
		{
			string d = DummyClasses.Get(i);
			d.ToLower();
			if (d == lower)
				return true;
		}
		return false;
	}

	void AddUniqueDummyClass(string cls)
	{
		if (cls == "" || IsDummyClass(cls))
			return;
		DummyClasses.Insert(cls);
	}
}
