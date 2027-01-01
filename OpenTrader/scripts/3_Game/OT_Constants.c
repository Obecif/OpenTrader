enum EOpenTraderRPC
{
	RPC_OT_SYNC_BEGIN = 742100,
	RPC_OT_SYNC_CURRENCIES = 742101,
	RPC_OT_SYNC_TRADERS = 742102,
	RPC_OT_SYNC_CATEGORIES = 742103,
	RPC_OT_SYNC_DUMMIES = 742104,
	RPC_OT_SYNC_MARKERS = 742105,
	RPC_OT_SYNC_ITEMS = 742106,
	RPC_OT_SYNC_COMPLETE = 742107,
	RPC_OT_BUY_ITEM = 742108,
	RPC_OT_SELL_ITEM = 742109,
	RPC_OT_BUY_RESULT = 742110,
	RPC_OT_NOTIFY = 742111,
	RPC_OT_SAFEZONE_STATE = 742112,
	RPC_OT_QUERY_SELLABLE_VEHICLES = 742113,
	RPC_OT_SELLABLE_VEHICLES = 742114
}

class OT_Const
{
	static const int MENU_ID = 742201;

	static const int QTY_MAX = -1;
	static const int QTY_VEHICLE = -2;
	static const int QTY_MAGAZINE = -3;
	static const int QTY_WEAPON = -4;
	static const int QTY_STEAK = -5;
	static const int QTY_VEHICLE_NO_KEY = -6;
	static const int QTY_KEY_DUPLICATE = -7;
	static const int QTY_KEY_LOST = -8;

	static const int MAX_RPC_BYTE_BUDGET = 650;
	static const int MAX_ITEMS_PER_CHUNK = 12;
	static const int MAX_MARKERS_PER_CHUNK = 12;
	static const int MAX_PARSE_LINES = 50000;
	static const int MAX_INCLUDE_DEPTH = 16;

	static const string PROFILE_DIR_PRIMARY = "$profile:OpenTrader\\";
	static const string PROFILE_DIR_LEGACY = "$profile:Trader\\";
	static const string LOG_DIR = "$profile:OpenTrader\\Logs\\";

	static const string FILE_CONFIG = "TraderConfig.txt";
	static const string FILE_OBJECTS = "TraderObjects.txt";
	static const string FILE_VARIABLES = "TraderVariables.txt";
	static const string FILE_VEHICLE_PARTS = "TraderVehicleParts.txt";
	static const string FILE_ADMINS = "TraderAdmins.txt";

	static const int VEH_PERSIST_MAGIC = 0x4F545631;
	static const int KEY_PERSIST_MAGIC = 0x4F544B31;
	static const int CLEANUP_UNLOCK_STRIKES = 3;

	static const float DEFAULT_BUY_SELL_TIMER = 0.3;
	static const float DEFAULT_VEH_CLEANUP_MIN = 15.0;
	static const float DEFAULT_SAFEZONE_TIMEOUT = 30.0;
	static const float DEFAULT_TRADE_DISTANCE = 2.4;
}
