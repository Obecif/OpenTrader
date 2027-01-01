class OT_ConfigHelper
{
	static string TrimAll(string input)
	{
		string s = input;
		s.Replace("\r", "");
		s.Replace("\n", "");
		s.Replace("\t", " ");
		s = s.Trim();
		return s;
	}

	static string StripComment(string input)
	{
		string s = input;
		int idx = s.IndexOf("//");
		if (idx >= 0)
			s = s.Substring(0, idx);
		return TrimAll(s);
	}

	static string RemoveTag(string line, string tag)
	{
		string s = line;
		s.Replace(tag, "");
		return TrimAll(s);
	}

	static vector ParseVector(string csv)
	{
		string clean = TrimAll(csv);
		TStringArray parts = new TStringArray;
		clean.Split(",", parts);
		if (parts.Count() < 3)
			return vector.Zero;
		float x = TrimAll(parts.Get(0)).ToFloat();
		float y = TrimAll(parts.Get(1)).ToFloat();
		float z = TrimAll(parts.Get(2)).ToFloat();
		return Vector(x, y, z);
	}

	static int ParseQuantityToken(string rawToken)
	{
		string t = TrimAll(rawToken);
		t.ToUpper();
		if (t == "*" || t == "")
			return OT_Const.QTY_MAX;
		if (t == "V")
			return OT_Const.QTY_VEHICLE;
		if (t == "VNK")
			return OT_Const.QTY_VEHICLE_NO_KEY;
		if (t == "M")
			return OT_Const.QTY_MAGAZINE;
		if (t == "W")
			return OT_Const.QTY_WEAPON;
		if (t == "S")
			return OT_Const.QTY_STEAK;
		if (t == "K")
			return OT_Const.QTY_KEY_DUPLICATE;
		if (t == "KL")
			return OT_Const.QTY_KEY_LOST;

		int parsed = t.ToInt();
		if (parsed < 0)
			return OT_Const.QTY_MAX;
		return parsed;
	}

	static bool IsValidClassname(string cls)
	{
		if (cls == "")
			return false;

		string path = CFG_VEHICLESPATH + " " + cls;
		if (GetGame().ConfigIsExisting(path) && GetGame().ConfigGetInt(path + " scope") >= 1)
			return true;

		path = CFG_MAGAZINESPATH + " " + cls;
		if (GetGame().ConfigIsExisting(path) && GetGame().ConfigGetInt(path + " scope") >= 1)
			return true;

		path = CFG_WEAPONSPATH + " " + cls;
		if (GetGame().ConfigIsExisting(path) && GetGame().ConfigGetInt(path + " scope") >= 1)
			return true;

		return false;
	}

	static string FindConfigRoot(string cls)
	{
		if (cls == "")
			return "";
		if (GetGame().ConfigIsExisting(CFG_VEHICLESPATH + " " + cls))
			return CFG_VEHICLESPATH + " " + cls;
		if (GetGame().ConfigIsExisting(CFG_MAGAZINESPATH + " " + cls))
			return CFG_MAGAZINESPATH + " " + cls;
		if (GetGame().ConfigIsExisting(CFG_WEAPONSPATH + " " + cls))
			return CFG_WEAPONSPATH + " " + cls;
		return "";
	}

	static int GetMagazineMaxCount(string cls)
	{
		string path = CFG_MAGAZINESPATH + " " + cls + " count";
		if (GetGame().ConfigIsExisting(path))
			return GetGame().ConfigGetInt(path);
		return -1;
	}

	static int GetItemMaxQuantity(string cls)
	{
		if (cls == "")
			return -1;

		int magCount = GetMagazineMaxCount(cls);
		if (magCount > 0)
			return magCount;

		string root = FindConfigRoot(cls);
		if (root != "" && GetGame().ConfigIsExisting(root + " varQuantityMax"))
			return Math.Round(GetGame().ConfigGetFloat(root + " varQuantityMax"));

		return -1;
	}

	static bool HasQuantityBar(string cls)
	{
		string root = FindConfigRoot(cls);
		if (root == "")
			return false;

		if (GetGame().ConfigIsExisting(root + " varQuantityBar") && GetGame().ConfigGetInt(root + " varQuantityBar") == 1)
			return true;

		if (GetGame().ConfigIsExisting(root + " liquidContainerType"))
		{
			string lct = "";
			GetGame().ConfigGetText(root + " liquidContainerType", lct);
			if (lct != "")
				return true;
		}
		return false;
	}

	static bool IsQuantityDiscrete(string cls)
	{
		if (HasQuantityBar(cls))
			return false;
		return (GetItemMaxQuantity(cls) > 0);
	}

	static int GetItemSlotCount(string cls)
	{
		string root = FindConfigRoot(cls);
		if (root == "")
			return 0;
		TIntArray size = new TIntArray;
		GetGame().ConfigGetIntArray(root + " itemSize", size);
		if (size.Count() >= 2)
			return size.Get(0) * size.Get(1);
		return 0;
	}

	static string GetItemDisplayName(string cls)
	{
		if (cls == "")
			return "";
		string root = FindConfigRoot(cls);
		if (root != "" && GetGame().ConfigIsExisting(root + " displayName"))
		{
			string disp = "";
			GetGame().ConfigGetText(root + " displayName", disp);
			if (disp != "")
				return disp;
		}
		return cls;
	}

	static string ResolveLegacyClassname(string cls, bool autoMap)
	{
		if (!autoMap || cls == "")
			return cls;

		if (IsValidClassname(cls))
			return cls;

		string lower = cls;
		lower.ToLower();

		string mapped = "";
		if (lower == "moneyruble1") mapped = "OT_Banknote_1";
		else if (lower == "moneyruble5") mapped = "OT_Banknote_5";
		else if (lower == "moneyruble10") mapped = "OT_Banknote_10";
		else if (lower == "moneyruble25") mapped = "OT_Banknote_25";
		else if (lower == "moneyruble50") mapped = "OT_Banknote_50";
		else if (lower == "moneyruble100") mapped = "OT_Banknote_100";
		else if (lower == "tm_wallet") mapped = "OT_Wallet";
		else if (lower == "land_roadcone") mapped = "OT_RoadCone";
		else if (lower == "vehiclekeyred") mapped = "OT_VehicleKey_Red";
		else if (lower == "vehiclekeyblue") mapped = "OT_VehicleKey_Blue";
		else if (lower == "vehiclekeygreen") mapped = "OT_VehicleKey_Green";
		else if (lower == "vehiclekeyyellow") mapped = "OT_VehicleKey_Yellow";
		else if (lower == "vehiclekeywhite") mapped = "OT_VehicleKey_White";
		else if (lower.IndexOf("vehiclekey") == 0) mapped = "OT_VehicleKey";

		if (mapped != "")
		{
			OT_Logger.LogServer("Auto-mapped missing legacy classname '" + cls + "' -> '" + mapped + "'");
			return mapped;
		}
		return cls;
	}

	static string FormatNumber(int value)
	{
		bool neg = (value < 0);
		int absVal = value;
		if (neg)
			absVal = -value;
		string raw = absVal.ToString();
		int len = raw.Length();
		if (len <= 3)
		{
			if (neg)
				return "-" + raw;
			return raw;
		}
		string outStr = "";
		int count = 0;
		for (int i = len - 1; i >= 0; i--)
		{
			if (count > 0 && (count % 3) == 0)
				outStr = " " + outStr;
			outStr = raw.Substring(i, 1) + outStr;
			count++;
		}
		if (neg)
			outStr = "-" + outStr;
		return outStr;
	}

	static bool AreItemsCompatible(string weaponCls, string candidateCls)
	{
		if (weaponCls == "" || candidateCls == "")
			return false;

		string wRoot = FindConfigRoot(weaponCls);
		string cRoot = FindConfigRoot(candidateCls);
		if (wRoot == "" || cRoot == "")
			return false;

		// 1. Check attachment slot overlap
		if (GetGame().ConfigIsExisting(wRoot + " attachments") && GetGame().ConfigIsExisting(cRoot + " inventorySlot"))
		{
			TStringArray wSlots = new TStringArray;
			GetGame().ConfigGetTextArray(wRoot + " attachments", wSlots);
			TStringArray cSlots = new TStringArray;
			GetGame().ConfigGetTextArray(cRoot + " inventorySlot", cSlots);
			if (cSlots.Count() == 0)
			{
				string singleSlot = "";
				GetGame().ConfigGetText(cRoot + " inventorySlot", singleSlot);
				if (singleSlot != "")
					cSlots.Insert(singleSlot);
			}
			for (int i = 0; i < cSlots.Count(); i++)
			{
				string cs = cSlots.Get(i);
				cs.ToLower();
				for (int j = 0; j < wSlots.Count(); j++)
				{
					string ws = wSlots.Get(j);
					ws.ToLower();
					if (cs == ws)
						return true;
				}
			}
		}

		// 2. Check magazine well overlap
		if (GetGame().ConfigIsExisting(wRoot + " magazineWell") && GetGame().ConfigIsExisting(cRoot + " magazineWell"))
		{
			TStringArray wMags = new TStringArray;
			GetGame().ConfigGetTextArray(wRoot + " magazineWell", wMags);
			TStringArray cMags = new TStringArray;
			GetGame().ConfigGetTextArray(cRoot + " magazineWell", cMags);
			for (int mi = 0; mi < cMags.Count(); mi++)
			{
				string cm = cMags.Get(mi);
				cm.ToLower();
				for (int mj = 0; mj < wMags.Count(); mj++)
				{
					string wm = wMags.Get(mj);
					wm.ToLower();
					if (cm == wm)
						return true;
				}
			}
		}

		return false;
	}
}

class OT_Logger
{
	protected static bool s_DirReady = false;

	protected static void EnsureDir()
	{
		if (s_DirReady)
			return;
		if (!FileExist(OT_Const.PROFILE_DIR_PRIMARY))
			MakeDirectory(OT_Const.PROFILE_DIR_PRIMARY);
		if (!FileExist(OT_Const.LOG_DIR))
			MakeDirectory(OT_Const.LOG_DIR);
		s_DirReady = true;
	}

	protected static string Timestamp()
	{
		int y, m, d, hh, mm, ss;
		GetYearMonthDay(y, m, d);
		GetHourMinuteSecond(hh, mm, ss);
		return string.Format("%1-%2-%3 %4:%5:%6", y, m.ToStringLen(2), d.ToStringLen(2), hh.ToStringLen(2), mm.ToStringLen(2), ss.ToStringLen(2));
	}

	protected static void AppendLine(string filename, string message)
	{
		if (!GetGame().IsServer())
			return;
		EnsureDir();
		FileHandle fh = OpenFile(OT_Const.LOG_DIR + filename, FileMode.APPEND);
		if (fh != 0)
		{
			FPrintln(fh, "[" + Timestamp() + "] " + message);
			CloseFile(fh);
		}
	}

	static void LogServer(string message)
	{
		Print("[OpenTrader] " + message);
		AppendLine("OpenTrader_Server.log", message);
	}

	static void LogTrade(string message)
	{
		Print("[OpenTrader][TRADE] " + message);
		AppendLine("OpenTrader_Trades.log", message);
	}
}
