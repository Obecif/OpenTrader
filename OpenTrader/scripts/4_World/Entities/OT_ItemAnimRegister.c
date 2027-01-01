// OpenTrader - 1-handed IK hand-grip profiles (v1.7.4)
// Clean-room standalone DayZ 1.30 script module.
//
// Calibrated with pixel-verified live DayZ 1.30 E_TRUE matrix (accounting for 180-deg Y_dz render flip)
// and verified on FINAL binarized ODOLs via DZObjectBuilder (import_p3d + import_anm + item_grip_attach + E_TRUE):
//   - OT_BanknoteBase   -> OpenTrader/anims/ot_banknote_ik.anm     (0.50mm bill, verbatim RightHand_Dummy from gpsreciever.anm, sb=1.0, ov=0, norm=100%, Thumb=0.49mm, Index=1.42mm, Middle=2.13mm, Ring=2.82mm, Pinky=3.76mm, camo is_sectional=True)
//   - OT_Wallet         -> dz/anims/anm/player/ik/gear/sewing_kit.anm (ov=0, norm=100%, Thumb=8.19mm, Index-Pinky=2.69..4.52mm, upright invView)
//   - OT_VehicleKeyBase -> OpenTrader/anims/ot_vehicle_key_ik.anm  (45-deg blade-out, buttons facing palm/thumb, relaxed natural fingers -28..+12 deg, verbatim RightHand_Dummy from gpsreciever.anm, sb=1.0, ov=0, norm=98.8%, Thumb=1.18mm, Index-Pinky=20.85..40.7mm tip clearance supporting fob on inner phalanges, camo odol_sections=2 is_sectional=True)

modded class ModItemRegisterCallbacks
{
	override void RegisterOneHanded(DayZPlayerType pType, DayzPlayerItemBehaviorCfg pBehavior)
	{
		super.RegisterOneHanded(pType, pBehavior);

		pType.AddItemInHandsProfileIK("OT_BanknoteBase", "dz/anims/workspaces/player/player_main/player_main_1h.asi", pBehavior, "OpenTrader/anims/ot_banknote_ik.anm");
		pType.AddItemInHandsProfileIK("OT_Wallet", "dz/anims/workspaces/player/player_main/player_main_1h.asi", pBehavior, "dz/anims/anm/player/ik/gear/sewing_kit.anm");
		pType.AddItemInHandsProfileIK("OT_VehicleKeyBase", "dz/anims/workspaces/player/player_main/player_main_1h.asi", pBehavior, "OpenTrader/anims/ot_vehicle_key_ik.anm");
	}
};
