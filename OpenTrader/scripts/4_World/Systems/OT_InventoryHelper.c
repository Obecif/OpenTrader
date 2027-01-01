class OT_InventoryHelper
{
	static int GetItemAmount(ItemBase item)
	{
		if (!item)
			return 0;

		Magazine mag = Magazine.Cast(item);
		if (mag)
			return mag.GetAmmoCount();

		if (!item.HasQuantity())
			return 1;

		return Math.Round(item.GetQuantity());
	}

	static void SetItemAmount(ItemBase item, int amount)
	{
		if (!item)
			return;

		int clamped = amount;
		if (clamped < 0)
			clamped = 0;

		Magazine mag = Magazine.Cast(item);
		if (mag)
		{
			if (GetGame().IsServer())
				mag.ServerSetAmmoCount(clamped);
			return;
		}

		if (item.HasQuantity())
			item.SetQuantity(clamped);
	}

	static int AddToExistingStack(ItemBase item, int amountToAdd)
	{
		if (!item || amountToAdd <= 0)
			return amountToAdd;

		Ammunition_Base ammo = Ammunition_Base.Cast(item);
		if (ammo && ammo.IsAmmoPile())
		{
			int curAmmo = ammo.GetAmmoCount();
			int maxAmmo = ammo.GetAmmoMax();
			int spaceA = maxAmmo - curAmmo;
			if (spaceA <= 0)
				return amountToAdd;
			int takeA = amountToAdd;
			if (takeA > spaceA)
				takeA = spaceA;
			ammo.ServerSetAmmoCount(curAmmo + takeA);
			return amountToAdd - takeA;
		}

		if (item.IsMagazine() || !item.HasQuantity() || OT_ConfigHelper.HasQuantityBar(item.GetType()))
			return amountToAdd;

		int cur = Math.Round(item.GetQuantity());
		int maxQ = item.GetQuantityMax();
		if (maxQ <= 0)
			return amountToAdd;
		int space = maxQ - cur;
		if (space <= 0)
			return amountToAdd;
		int take = amountToAdd;
		if (take > space)
			take = space;
		item.SetQuantity(cur + take);
		return amountToAdd - take;
	}

	static EntityAI CreateItemInPlayerInventory(string classname, notnull PlayerBase target, out InventoryLocationType locationType, bool groundFallback = true)
	{
		locationType = InventoryLocationType.UNKNOWN;
		if (!GetGame().IsServer() || !OT_ConfigHelper.IsValidClassname(classname))
			return null;

		GameInventory targetInv = target.GetInventory();
		if (!targetInv)
			return null;

		InventoryLocation loc = new InventoryLocation;
		EntityAI created = EntityAI.Cast(targetInv.CreateInInventory(classname));
		if (created)
		{
			created.GetInventory().GetCurrentInventoryLocation(loc);
			locationType = loc.GetType();
			return created;
		}

		int slotCount = targetInv.GetAttachmentSlotsCount();
		for (int i = 0; i < slotCount; i++)
		{
			int slotId = targetInv.GetAttachmentSlotId(i);
			EntityAI att = targetInv.FindAttachment(slotId);
			if (!att)
				continue;

			GameInventory attInv = att.GetInventory();
			if (!attInv)
				continue;
			if (!attInv.GetCargo() && attInv.GetAttachmentSlotsCount() <= 0)
				continue;

			created = EntityAI.Cast(attInv.CreateInInventory(classname));
			if (created)
			{
				created.GetInventory().GetCurrentInventoryLocation(loc);
				locationType = loc.GetType();
				return created;
			}
		}

		if (groundFallback)
		{
			created = EntityAI.Cast(GetGame().CreateObjectEx(classname, target.GetPosition(), ECE_PLACE_ON_SURFACE));
			if (created)
			{
				locationType = InventoryLocationType.GROUND;
				return created;
			}
		}

		return null;
	}

	static bool DeliverPurchasedItem(PlayerBase player, string itemType, int qtyMode, bool isCurrency, out string outDisplayName, out bool placedOnGround, out bool stackedIntoExisting)
	{
		outDisplayName = OT_ConfigHelper.GetItemDisplayName(itemType);
		placedOnGround = false;
		stackedIntoExisting = false;

		if (!player || !OT_ConfigHelper.IsValidClassname(itemType))
			return false;

		string lower = itemType;
		lower.ToLower();

		int maxQty = OT_ConfigHelper.GetItemMaxQuantity(itemType);
		bool hasBar = OT_ConfigHelper.HasQuantityBar(itemType);
		bool isMagMode = (qtyMode == OT_Const.QTY_MAGAZINE);
		bool isWeaponMode = (qtyMode == OT_Const.QTY_WEAPON);
		bool isSteakMode = (qtyMode == OT_Const.QTY_STEAK);
		bool isDiscrete = OT_ConfigHelper.IsQuantityDiscrete(itemType);

		int targetAmount = 1;
		bool useStackLoop = false;

		if (isMagMode)
		{
			targetAmount = OT_ConfigHelper.GetMagazineMaxCount(itemType);
			if (targetAmount < 0)
				targetAmount = 0;
		}
		else if (isWeaponMode || isSteakMode || hasBar)
		{
			targetAmount = 1;
		}
		else if (qtyMode == OT_Const.QTY_MAX)
		{
			if (isDiscrete && maxQty > 0)
			{
				targetAmount = maxQty;
				useStackLoop = true;
			}
		}
		else if (qtyMode > 0)
		{
			if (isDiscrete && maxQty > 0)
			{
				targetAmount = qtyMode;
				useStackLoop = true;
			}
			else
			{
				targetAmount = 1;
			}
		}

		int remaining = targetAmount;

		if (useStackLoop && !isMagMode && player.GetInventory())
		{
			array<EntityAI> existing = new array<EntityAI>;
			player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, existing);
			for (int i = 0; i < existing.Count() && remaining > 0; i++)
			{
				ItemBase exItem = ItemBase.Cast(existing.Get(i));
				if (!exItem || exItem.IsRuined() || exItem.IsSetForDeletion())
					continue;
				string exLower = exItem.GetType();
				exLower.ToLower();
				if (exLower != lower)
					continue;
				if (exItem.IsMagazine() && !Ammunition_Base.Cast(exItem))
					continue;

				int after = AddToExistingStack(exItem, remaining);
				if (after < remaining)
				{
					remaining = after;
					outDisplayName = exItem.GetDisplayName();
					stackedIntoExisting = true;
				}
			}
		}

		int safety = 0;
		while ((remaining > 0 || (!useStackLoop && safety == 0)) && safety < 50)
		{
			safety++;
			InventoryLocationType locType;
			EntityAI spawned = CreateItemInPlayerInventory(itemType, player, locType, true);
			if (!spawned || locType == InventoryLocationType.UNKNOWN)
			{
				if (safety == 1 && !stackedIntoExisting)
					return false;
				break;
			}

			outDisplayName = spawned.GetDisplayName();
			if (locType == InventoryLocationType.GROUND)
				placedOnGround = true;

			Magazine mag = Magazine.Cast(spawned);
			Ammunition_Base ammo = Ammunition_Base.Cast(spawned);
			if (mag && !ammo)
			{
				int fill = targetAmount;
				int cap = mag.GetAmmoMax();
				if (cap > 0 && fill > cap)
					fill = cap;
				if (isMagMode && cap > 0)
					fill = cap;
				if (qtyMode == OT_Const.QTY_MAX && cap > 0)
					fill = cap;
				if (fill < 0)
					fill = 0;
				mag.ServerSetAmmoCount(fill);
				remaining = 0;
				break;
			}

			ItemBase ib = ItemBase.Cast(spawned);
			if (!ib)
			{
				remaining = 0;
				break;
			}

			if (hasBar || isWeaponMode || isSteakMode)
			{
				if (ib.HasQuantity() && ib.GetQuantityMax() > 0)
					ib.SetQuantity(ib.GetQuantityMax());
				remaining = 0;
				break;
			}

			if (!useStackLoop)
			{
				remaining = 0;
				break;
			}

			int itemCap = maxQty;
			if (ammo)
			{
				int aCap = ammo.GetAmmoMax();
				if (aCap > 0)
					itemCap = aCap;
				int giveA = remaining;
				if (itemCap > 0 && giveA > itemCap)
					giveA = itemCap;
				ammo.ServerSetAmmoCount(giveA);
				remaining -= giveA;
			}
			else if (ib.HasQuantity() && ib.GetQuantityMax() > 0)
			{
				itemCap = ib.GetQuantityMax();
				int give = remaining;
				if (give > itemCap)
					give = itemCap;
				ib.SetQuantity(give);
				remaining -= give;
			}
			else
			{
				remaining = 0;
				break;
			}
		}

		return true;
	}

	static bool IsItemAttachedToParent(ItemBase item)
	{
		if (!item)
			return false;
		EntityAI parent = EntityAI.Cast(item.GetHierarchyParent());
		if (!parent)
			return false;
		GameInventory pInv = parent.GetInventory();
		if (!pInv)
			return false;
		InventoryLocation loc = new InventoryLocation;
		if (item.GetInventory().GetCurrentInventoryLocation(loc))
		{
			if (loc.GetType() == InventoryLocationType.ATTACHMENT && !parent.IsInherited(PlayerBase))
				return true;
		}
		return false;
	}

	static bool IsItemSellEligible(ItemBase item, bool isWeapon)
	{
		if (!item || item.IsRuined() || item.IsSetForDeletion())
			return false;
		if (IsItemAttachedToParent(item))
			return false;

		GameInventory inv = item.GetInventory();
		if (inv)
		{
			if (!inv.CanRemoveEntity())
				return false;
			if (item.GetNumberOfItems() > 0)
				return false;
			if (!isWeapon && inv.AttachmentCount() > 0)
				return false;
		}
		return true;
	}

	static bool MatchesSellRule(ItemBase item, string clsLower, int qtyMode)
	{
		if (!item)
			return false;

		string t = item.GetType();
		t.ToLower();
		if (t != clsLower)
			return false;

		if (qtyMode == OT_Const.QTY_WEAPON || qtyMode == OT_Const.QTY_MAGAZINE)
			return true;

		if (qtyMode == OT_Const.QTY_STEAK)
		{
			Edible_Base edible = Edible_Base.Cast(item);
			if (edible && edible.GetFoodStage() && edible.GetFoodStageType() == FoodStageType.ROTTEN)
				return false;
			int maxSteak = OT_ConfigHelper.GetItemMaxQuantity(item.GetType());
			if (maxSteak > 0 && GetItemAmount(item) < Math.Round(maxSteak * 0.5))
				return false;
			return true;
		}

		if (qtyMode == OT_Const.QTY_MAX)
		{
			// Prevent split-stack money dupe: discrete non-bar items (including loose ammo piles, which inherit Magazine) sold as * must be full stack
			if (!OT_ConfigHelper.HasQuantityBar(item.GetType()) && (!item.IsMagazine() || Ammunition_Base.Cast(item) != null) && OT_ConfigHelper.IsQuantityDiscrete(item.GetType()))
			{
				int maxFull = OT_ConfigHelper.GetItemMaxQuantity(item.GetType());
				if (maxFull > 0 && GetItemAmount(item) < maxFull)
					return false;
			}
			return true;
		}

		if (qtyMode < 0 || OT_ConfigHelper.HasQuantityBar(item.GetType()))
			return true;

		return (GetItemAmount(item) >= qtyMode);
	}

	static ItemBase FindSellableItem(PlayerBase player, string classname, int qtyMode)
	{
		if (!player || classname == "")
			return null;

		string lower = classname;
		lower.ToLower();
		bool isWeapon = (qtyMode == OT_Const.QTY_WEAPON);
		bool isMag = (qtyMode == OT_Const.QTY_MAGAZINE);

		if (isMag)
		{
			// Prefer selling empty/lowest-ammo magazine first so players don't lose full mags
			ItemBase bestMag = null;
			int bestAmmo = int.MAX;
			ItemBase handMag = ItemBase.Cast(player.GetHumanInventory().GetEntityInHands());
			if (handMag && IsItemSellEligible(handMag, false) && MatchesSellRule(handMag, lower, qtyMode))
			{
				bestMag = handMag;
				bestAmmo = GetItemAmount(handMag);
			}
			if (player.GetInventory())
			{
				array<EntityAI> mItems = new array<EntityAI>;
				player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, mItems);
				for (int mi = 0; mi < mItems.Count(); mi++)
				{
					ItemBase mIt = ItemBase.Cast(mItems.Get(mi));
					if (!IsItemSellEligible(mIt, false) || !MatchesSellRule(mIt, lower, qtyMode))
						continue;
					int mAmmo = GetItemAmount(mIt);
					if (!bestMag || mAmmo < bestAmmo)
					{
						bestMag = mIt;
						bestAmmo = mAmmo;
					}
				}
			}
			return bestMag;
		}

		ItemBase attachedFallback = null;
		ItemBase inHands = ItemBase.Cast(player.GetHumanInventory().GetEntityInHands());
		if (inHands && IsItemSellEligible(inHands, isWeapon) && MatchesSellRule(inHands, lower, qtyMode))
		{
			if (!isWeapon || !inHands.GetInventory() || inHands.GetInventory().AttachmentCount() == 0)
				return inHands;
			attachedFallback = inHands;
		}

		if (!player.GetInventory())
			return attachedFallback;

		array<EntityAI> items = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);
		for (int i = 0; i < items.Count(); i++)
		{
			ItemBase it = ItemBase.Cast(items.Get(i));
			if (!IsItemSellEligible(it, isWeapon))
				continue;
			if (MatchesSellRule(it, lower, qtyMode))
			{
				if (isWeapon && it.GetInventory() && it.GetInventory().AttachmentCount() > 0)
				{
					if (!attachedFallback)
						attachedFallback = it;
					continue;
				}
				return it;
			}
		}
		return attachedFallback;
	}

	static bool RemoveSoldItem(ItemBase item, string classname, int qtyMode)
	{
		if (!IsItemSellEligible(item, qtyMode == OT_Const.QTY_WEAPON))
			return false;

		string lower = classname;
		lower.ToLower();
		if (!MatchesSellRule(item, lower, qtyMode))
			return false;

		if (qtyMode == OT_Const.QTY_WEAPON || qtyMode == OT_Const.QTY_MAGAZINE || qtyMode == OT_Const.QTY_STEAK || qtyMode <= 0 || OT_ConfigHelper.HasQuantityBar(item.GetType()))
		{
			GetGame().ObjectDelete(item);
			return true;
		}

		int cur = GetItemAmount(item);
		if (cur < qtyMode)
			return false;
		if (cur == qtyMode)
			GetGame().ObjectDelete(item);
		else
			SetItemAmount(item, cur - qtyMode);
		return true;
	}

	static int CountPlayerCurrency(PlayerBase player, OT_CatalogStore catalog)
	{
		if (!player || !player.GetInventory() || !catalog || !catalog.Currencies)
			return 0;

		int total = 0;
		int currCount = catalog.Currencies.Count();
		if (currCount == 0)
			return 0;

		array<EntityAI> items = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);

		for (int i = 0; i < items.Count(); i++)
		{
			ItemBase it = ItemBase.Cast(items.Get(i));
			if (!it || it.IsRuined() || it.IsSetForDeletion())
				continue;

			string t = it.GetType();
			t.ToLower();
			for (int j = 0; j < currCount; j++)
			{
				OT_CurrencyDef cd = catalog.Currencies.Get(j);
				if (!cd || cd.Value <= 0)
					continue;
				string cLow = cd.ClassName;
				cLow.ToLower();
				if (t != cLow)
					continue;

				int amt = GetItemAmount(it);
				if (amt <= 0)
					continue;
				if (amt > (int.MAX - total) / cd.Value)
					return int.MAX;
				total += amt * cd.Value;
			}
		}
		return total;
	}

	static void GrantPlayerCurrency(PlayerBase player, OT_CatalogStore catalog, int amount, out bool anyOnGround)
	{
		anyOnGround = false;
		if (!player || !catalog || !catalog.Currencies || amount <= 0)
			return;

		int remaining = amount;
		for (int i = catalog.Currencies.Count() - 1; i >= 0 && remaining > 0; i--)
		{
			OT_CurrencyDef cd = catalog.Currencies.Get(i);
			if (!cd || cd.Value <= 0)
				continue;

			int maxStack = OT_ConfigHelper.GetItemMaxQuantity(cd.ClassName);
			if (maxStack <= 0)
				maxStack = 1;

			int notesNeeded = remaining / cd.Value;
			int safety = 0;
			while (notesNeeded > 0 && safety < 500)
			{
				safety++;
				int batch = notesNeeded;
				if (batch > maxStack)
					batch = maxStack;

				string dummyName;
				bool onGround;
				bool dummyStacked;
				if (!DeliverPurchasedItem(player, cd.ClassName, batch, true, dummyName, onGround, dummyStacked))
				{
					OT_Logger.LogServer("ERROR: Failed to grant currency " + cd.ClassName + " x" + batch + " (remaining=" + remaining + ")");
					break;
				}
				if (onGround)
					anyOnGround = true;
				remaining -= batch * cd.Value;
				notesNeeded = remaining / cd.Value;
			}
		}
		if (remaining > 0)
			OT_Logger.LogServer("WARNING: Currency payout remainder could not be issued: " + remaining);
	}

	static void DeductPlayerCurrency(PlayerBase player, OT_CatalogStore catalog, int cost, out bool changeOnGround)
	{
		changeOnGround = false;
		if (!player || !player.GetInventory() || !catalog || !catalog.Currencies || cost <= 0)
			return;

		int remaining = cost;
		array<EntityAI> items = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);

		for (int i = 0; i < catalog.Currencies.Count() && remaining > 0; i++)
		{
			OT_CurrencyDef cd = catalog.Currencies.Get(i);
			if (!cd || cd.Value <= 0)
				continue;
			string cLow = cd.ClassName;
			cLow.ToLower();

			for (int j = 0; j < items.Count() && remaining > 0; j++)
			{
				ItemBase it = ItemBase.Cast(items.Get(j));
				if (!it || it.IsRuined() || it.IsSetForDeletion())
					continue;
				string tLow = it.GetType();
				tLow.ToLower();
				if (tLow != cLow)
					continue;

				int amt = GetItemAmount(it);
				if (amt <= 0)
					continue;

				bool exceeds = (amt > int.MAX / cd.Value) || ((amt * cd.Value) > remaining);
				if (exceeds)
				{
					int unitsToTake = remaining / cd.Value;
					if (unitsToTake > 0)
					{
						amt -= unitsToTake;
						remaining -= unitsToTake * cd.Value;
						if (amt <= 0)
						{
							GetGame().ObjectDelete(it);
							continue;
						}
						SetItemAmount(it, amt);
					}
					if (remaining > 0 && remaining < cd.Value)
					{
						// Break one larger bill and refund exact change
						int change = cd.Value - remaining;
						amt -= 1;
						if (amt <= 0)
							GetGame().ObjectDelete(it);
						else
							SetItemAmount(it, amt);
						remaining = 0;
						GrantPlayerCurrency(player, catalog, change, changeOnGround);
						return;
					}
				}
				else
				{
					int stackVal = amt * cd.Value;
					GetGame().ObjectDelete(it);
					remaining -= stackVal;
				}
			}
		}
	}
}
