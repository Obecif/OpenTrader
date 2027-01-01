class OT_TraderMenu: UIScriptedMenu
{
	protected PlayerBase m_Player;
	protected OT_CatalogStore m_Catalog;
	protected int m_MarkerIndex = -1;
	protected int m_TraderId = -1;

	protected TextWidget m_TitleText;
	protected CheckBoxWidget m_SellablesCheckbox;
	protected ButtonWidget m_BtnCatPrev;
	protected ButtonWidget m_BtnCatNext;
	protected TextWidget m_TxtCategory;
	protected EditBoxWidget m_SearchBox;
	protected TextWidget m_BalanceValue;
	protected TextListboxWidget m_ItemList;
	protected TextWidget m_WeightText;
	protected TextWidget m_QuantityText;
	protected TextWidget m_OwnedText;
	protected TextWidget m_ModeText;
	protected MultilineTextWidget m_DescText;
	protected Widget m_PreviewFrame;
	protected ItemPreviewWidget m_PreviewWidget;
	protected ButtonWidget m_BtnClose;
	protected ImageWidget m_BtnBuyBg;
	protected ButtonWidget m_BtnBuy;
	protected ImageWidget m_BtnSellBg;
	protected ButtonWidget m_BtnSell;

	protected ref array<ref OT_CategoryDef> m_TraderCategories;
	protected ref array<ref OT_CatalogItem> m_FilteredItems;
	protected ref map<string, int> m_InvCounts;
	protected ref map<string, bool> m_SellableCache;
	protected ref map<string, bool> m_SellableVehicles;
	protected ref map<string, bool> m_CompatCache;
	protected static ref map<string, string> s_ConfigLabelMap;

	protected EntityAI m_PreviewEntity;
	protected bool m_HudHiddenByMenu = false;
	protected string m_LastHandsType = "";
	protected int m_SelectedCategoryIdx = 0;
	protected int m_LastSelectedRow = -1;
	protected string m_LastSearch = "";
	protected bool m_SellablesOnly = false;
	protected int m_PlayerBalance = 0;
	protected float m_BuyCooldown = 0.0;
	protected float m_SellCooldown = 0.0;
	protected float m_PollTimer = 0.0;
	protected float m_InvRefreshTimer = 0.0;
	protected bool m_InvDirty = true;
	protected vector m_PreviewOri = vector.Zero;
	protected int m_DragStartX = 0;
	protected int m_DragStartY = 0;
	protected bool m_IsDraggingPreview = false;

	void ~OT_TraderMenu()
	{
		if (GetGame())
		{
			if (GetGame().GetDragQueue())
				GetGame().GetDragQueue().RemoveCalls(this);
			if (m_PreviewEntity)
			{
				GetGame().ObjectDelete(m_PreviewEntity);
				m_PreviewEntity = null;
			}
			if (m_HudHiddenByMenu && GetGame().GetMission())
			{
				Hud hud = GetGame().GetMission().GetHud();
				if (hud)
				{
					hud.ShowHudUI(true);
					hud.ShowQuickbarUI(true);
				}
				m_HudHiddenByMenu = false;
			}
		}
		if (m_Player && m_Player.m_OT_ActiveMenu == this)
			m_Player.m_OT_ActiveMenu = null;
	}

	override Widget Init()
	{
		m_Player = PlayerBase.Cast(GetGame().GetPlayer());
		DayZGame game = DayZGame.Cast(GetGame());
		if (game)
			m_Catalog = game.OT_GetCatalog();

		layoutRoot = GetGame().GetWorkspace().CreateWidgets("OpenTrader/gui/layouts/OpenTraderMenu.layout");
		if (!layoutRoot)
			return null;

		m_TitleText = TextWidget.Cast(layoutRoot.FindAnyWidget("ot_title_text"));
		m_SellablesCheckbox = CheckBoxWidget.Cast(layoutRoot.FindAnyWidget("ot_chk_sellables"));
		m_BtnCatPrev = ButtonWidget.Cast(layoutRoot.FindAnyWidget("ot_btn_cat_prev"));
		m_BtnCatNext = ButtonWidget.Cast(layoutRoot.FindAnyWidget("ot_btn_cat_next"));
		m_TxtCategory = TextWidget.Cast(layoutRoot.FindAnyWidget("ot_txt_category"));
		m_SearchBox = EditBoxWidget.Cast(layoutRoot.FindAnyWidget("ot_edit_search"));
		m_BalanceValue = TextWidget.Cast(layoutRoot.FindAnyWidget("ot_txt_balance_value"));
		m_ItemList = TextListboxWidget.Cast(layoutRoot.FindAnyWidget("ot_list_items"));
		m_WeightText = TextWidget.Cast(layoutRoot.FindAnyWidget("ot_txt_weight"));
		m_QuantityText = TextWidget.Cast(layoutRoot.FindAnyWidget("ot_txt_quantity"));
		m_OwnedText = TextWidget.Cast(layoutRoot.FindAnyWidget("ot_txt_owned"));
		m_ModeText = TextWidget.Cast(layoutRoot.FindAnyWidget("ot_txt_mode"));
		m_DescText = MultilineTextWidget.Cast(layoutRoot.FindAnyWidget("ot_txt_desc"));
		m_PreviewFrame = layoutRoot.FindAnyWidget("ot_preview_frame");
		m_PreviewWidget = ItemPreviewWidget.Cast(layoutRoot.FindAnyWidget("ot_preview_widget"));
		m_BtnClose = ButtonWidget.Cast(layoutRoot.FindAnyWidget("ot_btn_close"));
		m_BtnBuyBg = ImageWidget.Cast(layoutRoot.FindAnyWidget("ot_btn_buy_bg"));
		m_BtnBuy = ButtonWidget.Cast(layoutRoot.FindAnyWidget("ot_btn_buy"));
		m_BtnSellBg = ImageWidget.Cast(layoutRoot.FindAnyWidget("ot_btn_sell_bg"));
		m_BtnSell = ButtonWidget.Cast(layoutRoot.FindAnyWidget("ot_btn_sell"));

		m_TraderCategories = new array<ref OT_CategoryDef>;
		m_FilteredItems = new array<ref OT_CatalogItem>;
		m_InvCounts = new map<string, int>;
		m_SellableCache = new map<string, bool>;
		m_SellableVehicles = new map<string, bool>;
		m_CompatCache = new map<string, bool>;
		OT_EnsureConfigLabelMap();

		if (m_SellablesCheckbox)
			m_SellablesCheckbox.SetChecked(false);

		return layoutRoot;
	}

	static void OT_EnsureConfigLabelMap()
	{
		if (s_ConfigLabelMap)
			return;
		s_ConfigLabelMap = new map<string, string>;
		// Standard Trader Names
		s_ConfigLabelMap.Set("consume trader", "#STR_OT_TR_CONSUME");
		s_ConfigLabelMap.Set("misc trader", "#STR_OT_TR_MISC");
		s_ConfigLabelMap.Set("weapon trader", "#STR_OT_TR_WEAPON");
		s_ConfigLabelMap.Set("weapon supplies", "#STR_OT_TR_WEAPON_SUPPLIES");
		s_ConfigLabelMap.Set("clothing trader", "#STR_OT_TR_CLOTHING");
		s_ConfigLabelMap.Set("vehicles trader", "#STR_OT_TR_VEHICLES");
		s_ConfigLabelMap.Set("vehicle parts trader", "#STR_OT_TR_VEHICLE_PARTS");
		s_ConfigLabelMap.Set("boats trader", "#STR_OT_TR_BOATS");
		// Standard Category Names
		s_ConfigLabelMap.Set("vegetables", "#STR_OT_CAT_VEGETABLES");
		s_ConfigLabelMap.Set("packaged food", "#STR_OT_CAT_PACKAGED_FOOD");
		s_ConfigLabelMap.Set("party", "#STR_OT_CAT_PARTY");
		s_ConfigLabelMap.Set("meat", "#STR_OT_CAT_MEAT");
		s_ConfigLabelMap.Set("animal parts", "#STR_OT_CAT_ANIMAL_PARTS");
		s_ConfigLabelMap.Set("drinks", "#STR_OT_CAT_DRINKS");
		s_ConfigLabelMap.Set("medical supplies", "#STR_OT_CAT_MEDICAL_SUPPLIES");
		s_ConfigLabelMap.Set("medications", "#STR_OT_CAT_MEDICATIONS");
		s_ConfigLabelMap.Set("money exchange", "#STR_OT_CAT_MONEY_EXCHANGE");
		s_ConfigLabelMap.Set("tools (small)", "#STR_OT_CAT_TOOLS_SMALL");
		s_ConfigLabelMap.Set("tools (big)", "#STR_OT_CAT_TOOLS_BIG");
		s_ConfigLabelMap.Set("electronics", "#STR_OT_CAT_ELECTRONICS");
		s_ConfigLabelMap.Set("fire & lights", "#STR_OT_CAT_FIRE_LIGHTS");
		s_ConfigLabelMap.Set("cooking & hunting supplies", "#STR_OT_CAT_COOKING_HUNTING");
		s_ConfigLabelMap.Set("hardware supplies", "#STR_OT_CAT_HARDWARE");
		s_ConfigLabelMap.Set("flags", "#STR_OT_CAT_FLAGS");
		s_ConfigLabelMap.Set("seeds & lime", "#STR_OT_CAT_SEEDS_LIME");
		s_ConfigLabelMap.Set("fluffy pets <3", "#STR_OT_CAT_FLUFFY_PETS");
		s_ConfigLabelMap.Set("melee", "#STR_OT_CAT_MELEE");
		s_ConfigLabelMap.Set("sidearms", "#STR_OT_CAT_SIDEARMS");
		s_ConfigLabelMap.Set("rifles", "#STR_OT_CAT_RIFLES");
		s_ConfigLabelMap.Set("shotguns", "#STR_OT_CAT_SHOTGUNS");
		s_ConfigLabelMap.Set("submachine guns", "#STR_OT_CAT_SMG");
		s_ConfigLabelMap.Set("assault rifles", "#STR_OT_CAT_ASSAULT_RIFLES");
		s_ConfigLabelMap.Set("light machine guns", "#STR_OT_CAT_LMG");
		s_ConfigLabelMap.Set("sniper rifles", "#STR_OT_CAT_SNIPER_RIFLES");
		s_ConfigLabelMap.Set("crossbows", "#STR_OT_CAT_CROSSBOWS");
		s_ConfigLabelMap.Set("launchers and ammo", "#STR_OT_CAT_LAUNCHERS");
		s_ConfigLabelMap.Set("explosives and detonators", "#STR_OT_CAT_EXPLOSIVES");
		s_ConfigLabelMap.Set("grenades", "#STR_OT_CAT_GRENADES");
		s_ConfigLabelMap.Set("ammunition", "#STR_OT_CAT_AMMUNITION");
		s_ConfigLabelMap.Set("magazines", "#STR_OT_CAT_MAGAZINES");
		s_ConfigLabelMap.Set("handguards", "#STR_OT_CAT_HANDGUARDS");
		s_ConfigLabelMap.Set("buttstocks", "#STR_OT_CAT_BUTTSTOCKS");
		s_ConfigLabelMap.Set("optics", "#STR_OT_CAT_OPTICS");
		s_ConfigLabelMap.Set("supressors", "#STR_OT_CAT_SUPPRESSORS");
		s_ConfigLabelMap.Set("suppressors", "#STR_OT_CAT_SUPPRESSORS");
		s_ConfigLabelMap.Set("compensators", "#STR_OT_CAT_COMPENSATORS");
		s_ConfigLabelMap.Set("bayonets", "#STR_OT_CAT_BAYONETS");
		s_ConfigLabelMap.Set("flashlights", "#STR_OT_CAT_FLASHLIGHTS");
		s_ConfigLabelMap.Set("glasses", "#STR_OT_CAT_GLASSES");
		s_ConfigLabelMap.Set("armbands", "#STR_OT_CAT_ARMBANDS");
		s_ConfigLabelMap.Set("gloves", "#STR_OT_CAT_GLOVES");
		s_ConfigLabelMap.Set("hats & caps", "#STR_OT_CAT_HATS_CAPS");
		s_ConfigLabelMap.Set("helmets", "#STR_OT_CAT_HELMETS");
		s_ConfigLabelMap.Set("knights clothing", "#STR_OT_CAT_KNIGHTS");
		s_ConfigLabelMap.Set("masks", "#STR_OT_CAT_MASKS");
		s_ConfigLabelMap.Set("shirts", "#STR_OT_CAT_SHIRTS");
		s_ConfigLabelMap.Set("hoodies & sweater", "#STR_OT_CAT_HOODIES");
		s_ConfigLabelMap.Set("vests", "#STR_OT_CAT_VESTS");
		s_ConfigLabelMap.Set("jackets & coats", "#STR_OT_CAT_JACKETS");
		s_ConfigLabelMap.Set("skirts & dresses", "#STR_OT_CAT_SKIRTS");
		s_ConfigLabelMap.Set("pants", "#STR_OT_CAT_PANTS");
		s_ConfigLabelMap.Set("shoes & boots", "#STR_OT_CAT_SHOES");
		s_ConfigLabelMap.Set("ghillie", "#STR_OT_CAT_GHILLIE");
		s_ConfigLabelMap.Set("fancy dress", "#STR_OT_CAT_FANCY_DRESS");
		s_ConfigLabelMap.Set("holster & pouches", "#STR_OT_CAT_HOLSTER");
		s_ConfigLabelMap.Set("belt", "#STR_OT_CAT_BELT");
		s_ConfigLabelMap.Set("bags", "#STR_OT_CAT_BAGS");
		s_ConfigLabelMap.Set("handmade", "#STR_OT_CAT_HANDMADE");
		s_ConfigLabelMap.Set("vehicles", "#STR_OT_CAT_VEHICLES");
		s_ConfigLabelMap.Set("vehicle parts", "#STR_OT_CAT_VEHICLE_PARTS");
		s_ConfigLabelMap.Set("boats", "#STR_OT_CAT_BOATS");
	}

	static string LocalizeConfigLabel(string rawName)
	{
		if (rawName == "")
			return "";
		if (rawName.Length() > 1 && rawName.Substring(0, 1) == "#")
			return Widget.TranslateString(rawName);
		OT_EnsureConfigLabelMap();
		if (s_ConfigLabelMap)
		{
			string low = rawName;
			low.ToLower();
			string locKey = "";
			if (s_ConfigLabelMap.Find(low, locKey) && locKey != "")
				return Widget.TranslateString(locKey);
		}
		return rawName;
	}

	protected string OT_LocalizeConfigLabel(string rawName)
	{
		return LocalizeConfigLabel(rawName);
	}

	void OT_Setup(int markerIndex, int traderId)
	{
		m_MarkerIndex = markerIndex;
		m_TraderId = traderId;
		m_SelectedCategoryIdx = 0;
		m_LastSelectedRow = -1;
		m_LastSearch = "";
		m_InvDirty = true;
		m_InvRefreshTimer = 0.0;
		m_CompatCache.Clear();
		m_LastHandsType = "";

		if (!m_Catalog)
			return;

		OT_TraderDef td = m_Catalog.GetTraderById(m_TraderId);
		if (m_TitleText && td)
			m_TitleText.SetText(OT_LocalizeConfigLabel(td.Name));

		m_Catalog.GetCategoriesForTrader(m_TraderId, m_TraderCategories);
		OT_UpdateCategoryDisplay();

		OT_RebuildInventorySnapshot();
		OT_RequestSellableVehicles();
		OT_RefreshItemList();
	}

	protected void OT_UpdateCategoryDisplay()
	{
		if (!m_TxtCategory)
			return;
		if (m_SelectedCategoryIdx <= 0 || !m_TraderCategories || m_SelectedCategoryIdx > m_TraderCategories.Count())
		{
			m_SelectedCategoryIdx = 0;
			m_TxtCategory.SetText(Widget.TranslateString("#STR_OT_ALL_CATEGORIES"));
		}
		else
		{
			OT_CategoryDef cat = m_TraderCategories.Get(m_SelectedCategoryIdx - 1);
			if (cat)
				m_TxtCategory.SetText(OT_LocalizeConfigLabel(cat.Name));
			else
				m_TxtCategory.SetText(Widget.TranslateString("#STR_OT_ALL_CATEGORIES"));
		}
	}

	protected string OT_ExtractVariantSuffix(string cls)
	{
		int lastUs = -1;
		for (int i = 0; i < cls.Length(); i++)
		{
			if (cls.Substring(i, 1) == "_")
				lastUs = i;
		}
		if (lastUs >= 0 && lastUs + 1 < cls.Length())
			return cls.Substring(lastUs + 1, cls.Length() - lastUs - 1);
		return cls;
	}

	protected void OT_RequestSellableVehicles()
	{
		if (!m_Player || !m_Catalog)
			return;
		OT_MarkerDef marker = m_Catalog.GetMarkerByIndex(m_MarkerIndex);
		if (!marker || marker.VehicleSpawn == vector.Zero)
			return;
		ScriptRPC rpc = new ScriptRPC();
		rpc.Write(m_MarkerIndex);
		rpc.Send(m_Player, EOpenTraderRPC.RPC_OT_QUERY_SELLABLE_VEHICLES, true);
	}

	void OT_SetSellableVehicles(array<string> classes)
	{
		if (!m_SellableVehicles)
			m_SellableVehicles = new map<string, bool>;
		m_SellableVehicles.Clear();
		if (classes)
		{
			for (int i = 0; i < classes.Count(); i++)
			{
				string vt = classes.Get(i);
				vt.ToLower();
				m_SellableVehicles.Set(vt, true);
			}
		}
		if (m_SellablesOnly)
			OT_RefreshItemList();
		else
			OT_UpdateRowColors();
	}

	override void OnShow()
	{
		super.OnShow();
		if (GetGame().GetMission())
		{
			GetGame().GetMission().PlayerControlDisable(INPUT_EXCLUDE_ALL);
			Hud hud = GetGame().GetMission().GetHud();
			if (hud)
			{
				hud.ShowHudUI(false);
				hud.ShowQuickbarUI(false);
				m_HudHiddenByMenu = true;
			}
		}
		GetGame().GetUIManager().ShowUICursor(true);
	}

	override void OnHide()
	{
		super.OnHide();
		GetGame().GetDragQueue().RemoveCalls(this);
		m_IsDraggingPreview = false;
		SetFocus(null);
		OT_ClearPreview();
		if (m_Player && m_Player.m_OT_ActiveMenu == this)
			m_Player.m_OT_ActiveMenu = null;
		if (GetGame().GetMission())
		{
			Hud hud = GetGame().GetMission().GetHud();
			if (hud)
			{
				hud.ShowHudUI(true);
				hud.ShowQuickbarUI(true);
			}
			m_HudHiddenByMenu = false;
			GetGame().GetMission().PlayerControlEnable(true);
		}
		GetGame().GetUIManager().ShowUICursor(false);
	}

	protected void OT_ClearPreview()
	{
		if (m_PreviewWidget)
			m_PreviewWidget.SetItem(null);
		if (m_PreviewEntity)
		{
			GetGame().ObjectDelete(m_PreviewEntity);
			m_PreviewEntity = null;
		}
		if (m_WeightText) m_WeightText.SetText("");
		if (m_QuantityText) m_QuantityText.SetText("");
		if (m_OwnedText) m_OwnedText.SetText("");
		if (m_ModeText) m_ModeText.SetText("");
		if (m_DescText) m_DescText.SetText("");
		OT_UpdateButtons(null);
	}

	protected void OT_UpdateButtons(OT_CatalogItem ci)
	{
		string buyBase = Widget.TranslateString("#STR_OT_BUY");
		string sellBase = Widget.TranslateString("#STR_OT_SELL");
		bool canBuy = false;
		bool canSell = false;
		if (!ci)
		{
			if (m_BtnBuy)
			{
				m_BtnBuy.SetText(buyBase);
				m_BtnBuy.Enable(false);
			}
			if (m_BtnSell)
			{
				m_BtnSell.SetText(sellBase);
				m_BtnSell.Enable(false);
			}
			if (m_BtnBuyBg) m_BtnBuyBg.SetAlpha(0.32);
			if (m_BtnSellBg) m_BtnSellBg.SetAlpha(0.32);
			return;
		}

		if (m_BtnBuy)
		{
			if (ci.BuyPrice >= 0)
			{
				canBuy = (m_PreviewEntity != null && m_PlayerBalance >= ci.BuyPrice);
				m_BtnBuy.SetText(buyBase + " (" + OT_ConfigHelper.FormatNumber(ci.BuyPrice) + ")");
				m_BtnBuy.Enable(canBuy);
			}
			else
			{
				m_BtnBuy.SetText(buyBase);
				m_BtnBuy.Enable(false);
			}
		}

		if (m_BtnSell)
		{
			if (ci.SellPrice >= 0)
			{
				canSell = OT_IsSellableCached(ci);
				m_BtnSell.SetText(sellBase + " (" + OT_ConfigHelper.FormatNumber(ci.SellPrice) + ")");
				m_BtnSell.Enable(canSell);
			}
			else
			{
				m_BtnSell.SetText(sellBase);
				m_BtnSell.Enable(false);
			}
		}

		if (m_BtnBuyBg)
		{
			if (canBuy)
				m_BtnBuyBg.SetAlpha(1.0);
			else
				m_BtnBuyBg.SetAlpha(0.32);
		}
		if (m_BtnSellBg)
		{
			if (canSell)
				m_BtnSellBg.SetAlpha(1.0);
			else
				m_BtnSellBg.SetAlpha(0.32);
		}
	}

	protected void OT_RebuildInventorySnapshot()
	{
		m_InvCounts.Clear();
		m_SellableCache.Clear();
		m_PlayerBalance = 0;

		if (!m_Player || !m_Catalog)
			return;

		m_PlayerBalance = OT_InventoryHelper.CountPlayerCurrency(m_Player, m_Catalog);
		if (m_BalanceValue)
		{
			string currLabel = m_Catalog.CurrencyDisplayName;
			if (currLabel.Length() > 1 && currLabel.Substring(0, 1) == "#")
				currLabel = Widget.TranslateString(currLabel);
			m_BalanceValue.SetText(OT_ConfigHelper.FormatNumber(m_PlayerBalance) + " " + currLabel);
		}

		if (!m_Player.GetInventory())
			return;

		array<EntityAI> items = new array<EntityAI>;
		m_Player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);
		for (int i = 0; i < items.Count(); i++)
		{
			ItemBase it = ItemBase.Cast(items.Get(i));
			if (!it || it.IsRuined() || it.IsSetForDeletion())
				continue;
			string lower = it.GetType();
			lower.ToLower();
			int prev = 0;
			m_InvCounts.Find(lower, prev);
			m_InvCounts.Set(lower, prev + 1);
		}

		string curHands = "";
		if (m_Player.GetHumanInventory() && m_Player.GetHumanInventory().GetEntityInHands())
			curHands = m_Player.GetHumanInventory().GetEntityInHands().GetType();
		if (curHands != m_LastHandsType)
		{
			m_LastHandsType = curHands;
			m_CompatCache.Clear();
		}
	}

	protected bool OT_IsSellableCached(OT_CatalogItem item)
	{
		if (!item || item.SellPrice < 0)
			return false;

		string lower = item.ClassName;
		lower.ToLower();

		if (item.QuantityMode == OT_Const.QTY_VEHICLE || item.QuantityMode == OT_Const.QTY_VEHICLE_NO_KEY)
			return m_SellableVehicles.Contains(lower);

		if (!m_InvCounts.Contains(lower))
			return false;

		string cacheKey = lower + "|" + item.QuantityMode.ToString();
		bool cached = false;
		if (m_SellableCache.Find(cacheKey, cached))
			return cached;

		bool ok = (OT_InventoryHelper.FindSellableItem(m_Player, item.ClassName, item.QuantityMode) != null);
		m_SellableCache.Set(cacheKey, ok);
		return ok;
	}

	protected bool OT_IsCompatibleCached(string handsType, string candidateCls)
	{
		if (handsType == "" || candidateCls == "")
			return false;
		string key = handsType + "|" + candidateCls;
		bool cached = false;
		if (m_CompatCache.Find(key, cached))
			return cached;
		bool res = OT_ConfigHelper.AreItemsCompatible(handsType, candidateCls);
		m_CompatCache.Set(key, res);
		return res;
	}

	protected void OT_RefreshItemList()
	{
		if (!m_ItemList || !m_Catalog)
			return;

		m_ItemList.ClearItems();
		m_FilteredItems.Clear();

		string filter = "";
		if (m_SearchBox)
			filter = m_SearchBox.GetText();
		filter.ToLower();

		array<ref OT_CatalogItem> sourceItems = new array<ref OT_CatalogItem>;
		if (m_SelectedCategoryIdx == 0)
		{
			for (int allI = 0; allI < m_Catalog.Items.Count(); allI++)
			{
				OT_CatalogItem anyIt = m_Catalog.Items.Get(allI);
				if (anyIt && anyIt.TraderId == m_TraderId)
					sourceItems.Insert(anyIt);
			}
		}
		else
		{
			int catArrIdx = m_SelectedCategoryIdx - 1;
			if (catArrIdx >= 0 && catArrIdx < m_TraderCategories.Count())
			{
				OT_CategoryDef cat = m_TraderCategories.Get(catArrIdx);
				m_Catalog.GetItemsForTraderAndCategory(m_TraderId, cat.CategoryId, sourceItems);
			}
		}

		// First pass: count display name frequencies to disambiguate identical color/variant items
		ref map<string, int> nameCounts = new map<string, int>;
		ref array<string> rawNames = new array<string>;
		for (int n = 0; n < sourceItems.Count(); n++)
		{
			OT_CatalogItem nci = sourceItems.Get(n);
			if (!nci)
			{
				rawNames.Insert("");
				continue;
			}
			string ndisp = OT_ConfigHelper.GetItemDisplayName(nci.ClassName);
			if (ndisp.Length() > 1 && ndisp.Substring(0, 1) == "#")
				ndisp = Widget.TranslateString(ndisp);
			rawNames.Insert(ndisp);
			string nKey = ndisp;
			nKey.ToLower();
			int prevCnt = 0;
			nameCounts.Find(nKey, prevCnt);
			nameCounts.Set(nKey, prevCnt + 1);
		}

		for (int i = 0; i < sourceItems.Count(); i++)
		{
			OT_CatalogItem ci = sourceItems.Get(i);
			if (!ci)
				continue;

			if (m_SellablesOnly && !OT_IsSellableCached(ci))
				continue;

			string disp = rawNames.Get(i);
			string dupKey = disp;
			dupKey.ToLower();
			int dupCnt = 0;
			nameCounts.Find(dupKey, dupCnt);
			if (dupCnt > 1)
				disp = disp + " (" + OT_ExtractVariantSuffix(ci.ClassName) + ")";

			if (filter != "")
			{
				string dLow = disp;
				dLow.ToLower();
				string cLow = ci.ClassName;
				cLow.ToLower();
				if (!dLow.Contains(filter) && !cLow.Contains(filter))
					continue;
			}

			int rowIdx = m_ItemList.AddItem(disp, null, 0);
			string buyStr = "-";
			if (ci.BuyPrice >= 0)
				buyStr = OT_ConfigHelper.FormatNumber(ci.BuyPrice);
			string sellStr = "-";
			if (ci.SellPrice >= 0)
				sellStr = OT_ConfigHelper.FormatNumber(ci.SellPrice);

			m_ItemList.SetItem(rowIdx, buyStr, null, 1);
			m_ItemList.SetItem(rowIdx, sellStr, null, 2);
			m_FilteredItems.Insert(ci);
		}

		if (m_FilteredItems.Count() > 0)
		{
			m_ItemList.SelectRow(0);
			m_LastSelectedRow = 0;
			OT_UpdatePreview(m_FilteredItems.Get(0));
		}
		else
		{
			m_LastSelectedRow = -1;
			OT_ClearPreview();
		}
		OT_UpdateRowColors();
	}

	protected void OT_UpdateRowColors()
	{
		if (!m_ItemList)
			return;

		EntityAI inHands = null;
		if (m_Player && m_Player.GetHumanInventory())
			inHands = m_Player.GetHumanInventory().GetEntityInHands();

		int count = Math.Min(m_ItemList.GetNumItems(), m_FilteredItems.Count());
		for (int i = 0; i < count; i++)
		{
			OT_CatalogItem ci = m_FilteredItems.Get(i);
			if (!ci)
				continue;

			// Buy column
			if (ci.BuyPrice < 0)
				m_ItemList.SetItemColor(i, 1, ARGB(110, 150, 160, 168));
			else if (m_PlayerBalance >= ci.BuyPrice)
				m_ItemList.SetItemColor(i, 1, ARGB(255, 240, 245, 248));
			else
				m_ItemList.SetItemColor(i, 1, ARGB(255, 238, 86, 86));

			// Sell column
			if (ci.SellPrice < 0)
				m_ItemList.SetItemColor(i, 2, ARGB(110, 150, 160, 168));
			else if (OT_IsSellableCached(ci))
				m_ItemList.SetItemColor(i, 2, ARGB(255, 92, 236, 146));
			else
				m_ItemList.SetItemColor(i, 2, ARGB(255, 200, 208, 214));

			// Item column highlight for weapon in hands (deep blue = attached, cyan = compatible)
			if (inHands)
			{
				if (OT_IsAttachedOn(inHands, ci.ClassName))
					m_ItemList.SetItemColor(i, 0, ARGB(255, 100, 175, 255));
				else if (OT_IsCompatibleCached(inHands.GetType(), ci.ClassName))
					m_ItemList.SetItemColor(i, 0, ARGB(255, 108, 232, 244));
				else
					m_ItemList.SetItemColor(i, 0, ARGB(255, 240, 245, 248));
			}
			else
			{
				m_ItemList.SetItemColor(i, 0, ARGB(255, 240, 245, 248));
			}
		}

		int sel = m_ItemList.GetSelectedRow();
		if (sel >= 0 && sel < m_FilteredItems.Count())
			OT_UpdateButtons(m_FilteredItems.Get(sel));
	}

	protected bool OT_IsAttachedOn(EntityAI parent, string classname)
	{
		if (!parent || classname == "")
			return false;
		string low = classname;
		low.ToLower();
		GameInventory inv = parent.GetInventory();
		if (!inv)
			return false;
		for (int i = 0; i < inv.AttachmentCount(); i++)
		{
			EntityAI att = inv.GetAttachmentFromIndex(i);
			if (!att)
				continue;
			string aLow = att.GetType();
			aLow.ToLower();
			if (aLow == low)
				return true;
		}
		return false;
	}

	protected string OT_ResolvePreviewClass(string itemType, out bool isKit)
	{
		isKit = false;
		string lower = itemType;
		lower.ToLower();
		int len = itemType.Length();
		string candidate = itemType;

		if (len > 4 && lower.IndexOf("kit_") == 0)
		{
			candidate = itemType.Substring(4, len - 4);
			isKit = true;
		}
		else if (len > 4 && lower.Substring(len - 4, 4) == "_kit")
		{
			candidate = itemType.Substring(0, len - 4);
			isKit = true;
		}
		else if (len > 3 && lower.Substring(len - 3, 3) == "kit" && lower != "firstaidkit" && lower != "sewingkit" && lower != "leathersewingkit" && lower != "weaponcleaningkit" && lower != "tirerepairkit" && lower != "electronicrepairkit" && lower != "bloodtestkit" && lower != "startkitiv")
		{
			candidate = itemType.Substring(0, len - 3);
			isKit = true;
		}

		if (isKit && OT_ConfigHelper.IsValidClassname(candidate))
			return candidate;
		isKit = false;
		return itemType;
	}

	protected string OT_GetModeLabel(OT_CatalogItem ci)
	{
		if (!ci)
			return "";
		int qtyMode = ci.QuantityMode;
		if (qtyMode == OT_Const.QTY_VEHICLE) return Widget.TranslateString("#STR_OT_MODE_VEHICLE_KEY");
		if (qtyMode == OT_Const.QTY_VEHICLE_NO_KEY) return Widget.TranslateString("#STR_OT_MODE_VEHICLE");
		if (qtyMode == OT_Const.QTY_WEAPON) return Widget.TranslateString("#STR_OT_MODE_WEAPON");
		if (qtyMode == OT_Const.QTY_STEAK) return Widget.TranslateString("#STR_OT_MODE_FOOD");
		if (qtyMode == OT_Const.QTY_KEY_DUPLICATE) return Widget.TranslateString("#STR_OT_MODE_KEY_DUP");
		if (qtyMode == OT_Const.QTY_KEY_LOST) return Widget.TranslateString("#STR_OT_MODE_KEY_LOST");
		if (qtyMode == OT_Const.QTY_MAGAZINE)
		{
			// Only show magazine label for actual weapon magazines, not cooking pots/barrels tagged M in legacy configs
			if (m_PreviewEntity && m_PreviewEntity.IsMagazine() && Ammunition_Base.Cast(m_PreviewEntity) == null)
				return Widget.TranslateString("#STR_OT_MODE_MAGAZINE");
			return "";
		}
		if (qtyMode == OT_Const.QTY_MAX)
		{
			// Only show full-stack label for real multi-unit discrete stacks (e.g. nails, ammo piles, rags)
			if (!OT_ConfigHelper.HasQuantityBar(ci.ClassName) && OT_ConfigHelper.IsQuantityDiscrete(ci.ClassName) && OT_ConfigHelper.GetItemMaxQuantity(ci.ClassName) > 1)
				return Widget.TranslateString("#STR_OT_MODE_FULL");
			return "";
		}
		return "";
	}

	protected void OT_UpdatePreview(OT_CatalogItem ci)
	{
		OT_ClearPreview();
		if (!ci)
			return;

		bool isKit;
		string previewCls = OT_ResolvePreviewClass(ci.ClassName, isKit);
		m_PreviewEntity = EntityAI.Cast(GetGame().CreateObject(previewCls, "0 0 0", true, false, true));
		if (!m_PreviewEntity && previewCls != ci.ClassName)
			m_PreviewEntity = EntityAI.Cast(GetGame().CreateObject(ci.ClassName, "0 0 0", true, false, true));

		m_PreviewOri = Vector(0, 180, 0);
		if (m_PreviewWidget)
		{
			m_PreviewWidget.SetItem(m_PreviewEntity);
			if (m_PreviewEntity)
				m_PreviewWidget.SetView(m_PreviewEntity.GetViewIndex());
			m_PreviewWidget.SetModelPosition(Vector(0.0, 0.0, 0.5));
			m_PreviewWidget.SetModelOrientation(m_PreviewOri);
		}

		if (m_OwnedText)
		{
			string low = ci.ClassName;
			low.ToLower();
			int ownedCount = 0;
			m_InvCounts.Find(low, ownedCount);
			m_OwnedText.SetText(Widget.TranslateString("#STR_OT_IN_INVENTORY") + " " + ownedCount.ToString());
		}

		if (m_ModeText)
			m_ModeText.SetText(OT_GetModeLabel(ci));

		if (m_PreviewEntity)
		{
			if (m_WeightText)
				m_WeightText.SetText(Widget.TranslateString("#STR_OT_WEIGHT") + " " + Math.Round(m_PreviewEntity.GetWeight()).ToString() + " " + Widget.TranslateString("#STR_OT_WEIGHT_UNIT"));

			if (m_QuantityText)
			{
				if (ci.QuantityMode > 0 && !OT_ConfigHelper.HasQuantityBar(ci.ClassName))
					m_QuantityText.SetText(Widget.TranslateString("#STR_OT_QUANTITY") + " " + ci.QuantityMode.ToString());
				else
				{
					int slots = OT_ConfigHelper.GetItemSlotCount(ci.ClassName);
					if (slots > 0)
						m_QuantityText.SetText(Widget.TranslateString("#STR_OT_SIZE") + " " + slots.ToString());
					else
						m_QuantityText.SetText(Widget.TranslateString("#STR_OT_QUANTITY") + " 1");
				}
			}

			if (m_DescText)
			{
				string desc = "";
				string root = OT_ConfigHelper.FindConfigRoot(ci.ClassName);
				if (root != "" && GetGame().ConfigIsExisting(root + " descriptionShort"))
					GetGame().ConfigGetText(root + " descriptionShort", desc);
				if (desc.Length() > 1 && desc.Substring(0, 1) == "#")
					desc = Widget.TranslateString(desc);
				if (isKit)
					desc = Widget.TranslateString("#STR_OT_KIT_PREFIX") + " " + desc;
				m_DescText.SetText(desc);
			}
		}
		else if (m_DescText)
		{
			m_DescText.SetText(Widget.TranslateString("#STR_OT_ERR_PREVIEW"));
		}
		OT_UpdateButtons(ci);
	}

	protected void OT_TriggerBuy(OT_CatalogItem selected)
	{
		if (!selected)
			return;
		if (!m_PreviewEntity)
		{
			OT_NotificationManager.GetInstance().AddMessage("#STR_OT_ITEM_INVALID", 4.0);
			return;
		}
		if (m_BuyCooldown > 0.0)
		{
			OT_NotificationManager.GetInstance().AddMessage("#STR_OT_NOT_THAT_FAST", 2.5);
			return;
		}
		m_BuyCooldown = m_Catalog.Vars.BuySellTimer;
		ScriptRPC buyRpc = new ScriptRPC();
		buyRpc.Write(m_MarkerIndex);
		buyRpc.Write(selected.ItemId);
		buyRpc.Send(m_Player, EOpenTraderRPC.RPC_OT_BUY_ITEM, true);
		m_InvRefreshTimer = 0.2;
	}

	protected void OT_TriggerSell(OT_CatalogItem selected)
	{
		if (!selected)
			return;
		if (m_SellCooldown > 0.0)
		{
			OT_NotificationManager.GetInstance().AddMessage("#STR_OT_NOT_THAT_FAST", 2.5);
			return;
		}
		m_SellCooldown = m_Catalog.Vars.BuySellTimer;
		ScriptRPC sellRpc = new ScriptRPC();
		sellRpc.Write(m_MarkerIndex);
		sellRpc.Write(selected.ItemId);
		sellRpc.Send(m_Player, EOpenTraderRPC.RPC_OT_SELL_ITEM, true);
		m_InvRefreshTimer = 0.2;
	}

	override void Update(float timeslice)
	{
		super.Update(timeslice);
		if (m_BuyCooldown > 0.0) m_BuyCooldown -= timeslice;
		if (m_SellCooldown > 0.0) m_SellCooldown -= timeslice;

		if (m_Player && m_Catalog)
		{
			OT_MarkerDef activeMarker = m_Catalog.GetMarkerByIndex(m_MarkerIndex);
			float maxDist = Math.Clamp(m_Catalog.Vars.TradingDistance, 1.0, 10.0) + 1.5;
			if (!m_Player.IsAlive() || m_Player.IsUnconscious() || m_Player.IsRestrained() || m_Player.IsInVehicle() || !activeMarker || vector.Distance(m_Player.GetPosition(), activeMarker.Position) > maxDist)
			{
				Close();
				return;
			}
		}

		// Smooth idle 3D turntable rotation when not dragging
		if (m_PreviewWidget && m_PreviewEntity && !m_IsDraggingPreview)
		{
			m_PreviewOri[1] = m_PreviewOri[1] + timeslice * 18.0;
			if (m_PreviewOri[1] >= 360.0)
				m_PreviewOri[1] = m_PreviewOri[1] - 360.0;
			m_PreviewWidget.SetModelOrientation(m_PreviewOri);
		}

		m_PollTimer += timeslice;
		m_InvRefreshTimer -= timeslice;

		if (m_PollTimer >= 0.1)
		{
			m_PollTimer = 0.0;
			if (m_SearchBox)
			{
				string curSearch = m_SearchBox.GetText();
				if (curSearch != m_LastSearch)
				{
					m_LastSearch = curSearch;
					OT_RefreshItemList();
					m_InvDirty = true;
				}
			}

			if (m_ItemList)
			{
				int row = m_ItemList.GetSelectedRow();
				if (row != m_LastSelectedRow)
				{
					m_LastSelectedRow = row;
					if (row >= 0 && row < m_FilteredItems.Count())
						OT_UpdatePreview(m_FilteredItems.Get(row));
					else
						OT_ClearPreview();
				}
			}
		}

		if (m_InvDirty || m_InvRefreshTimer <= 0.0)
		{
			m_InvDirty = false;
			m_InvRefreshTimer = 0.45;
			OT_RebuildInventorySnapshot();
			OT_UpdateRowColors();
		}
	}

	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		if (button == MouseState.LEFT && (w == m_PreviewFrame || w == m_PreviewWidget))
		{
			m_IsDraggingPreview = true;
			m_DragStartX = x;
			m_DragStartY = y;
			GetGame().GetDragQueue().Call(this, "OT_UpdatePreviewRotation");
			return true;
		}
		return super.OnMouseButtonDown(w, x, y, button);
	}

	void OT_UpdatePreviewRotation(int mouse_x, int mouse_y, bool is_dragging)
	{
		m_IsDraggingPreview = is_dragging;
		if (!m_PreviewWidget)
			return;
		int dx = mouse_x - m_DragStartX;
		int dy = mouse_y - m_DragStartY;
		m_PreviewOri[1] = m_PreviewOri[1] + dx * 0.6;
		m_PreviewOri[0] = Math.Clamp(m_PreviewOri[0] + dy * 0.4, -75.0, 75.0);
		m_DragStartX = mouse_x;
		m_DragStartY = mouse_y;
		m_PreviewWidget.SetModelOrientation(m_PreviewOri);
	}

	override bool OnDoubleClick(Widget w, int x, int y, int button)
	{
		if (w == m_ItemList && m_FilteredItems)
		{
			int row = m_ItemList.GetSelectedRow();
			if (row >= 0 && row < m_FilteredItems.Count())
			{
				OT_CatalogItem ci = m_FilteredItems.Get(row);
				if (ci && ci.BuyPrice >= 0)
					OT_TriggerBuy(ci);
				return true;
			}
		}
		return super.OnDoubleClick(w, x, y, button);
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w == m_BtnClose)
		{
			Close();
			return true;
		}

		if (w == m_SellablesCheckbox)
		{
			m_SellablesOnly = m_SellablesCheckbox.IsChecked();
			OT_RebuildInventorySnapshot();
			OT_RefreshItemList();
			return true;
		}

		if (w == m_BtnCatPrev || w == m_BtnCatNext)
		{
			int totalCats = 1;
			if (m_TraderCategories)
				totalCats = m_TraderCategories.Count() + 1;
			if (totalCats > 1)
			{
				if (w == m_BtnCatPrev)
				{
					m_SelectedCategoryIdx = m_SelectedCategoryIdx - 1;
					if (m_SelectedCategoryIdx < 0)
						m_SelectedCategoryIdx = totalCats - 1;
				}
				else
				{
					m_SelectedCategoryIdx = m_SelectedCategoryIdx + 1;
					if (m_SelectedCategoryIdx >= totalCats)
						m_SelectedCategoryIdx = 0;
				}
				OT_UpdateCategoryDisplay();
				OT_RefreshItemList();
			}
			return true;
		}

		if (!m_ItemList || !m_Catalog)
			return super.OnClick(w, x, y, button);

		int row = m_ItemList.GetSelectedRow();
		if (row < 0 || row >= m_FilteredItems.Count())
			return true;

		OT_CatalogItem selected = m_FilteredItems.Get(row);
		if (!selected)
			return true;

		if (w == m_BtnBuy)
		{
			OT_TriggerBuy(selected);
			return true;
		}

		if (w == m_BtnSell)
		{
			OT_TriggerSell(selected);
			return true;
		}

		return super.OnClick(w, x, y, button);
	}
}
