class OT_NotificationEntry
{
	protected Widget m_Root;
	protected RichTextWidget m_Text;
	protected float m_TimeLeft;
	protected bool m_IsExitCountdown;
	protected bool m_Active;

	bool Init(Widget parent, string message, float duration, bool isExitCountdown)
	{
		m_Root = GetGame().GetWorkspace().CreateWidgets("OpenTrader/gui/layouts/OpenTraderNotification.layout", parent);
		if (!m_Root)
			return false;

		m_Text = RichTextWidget.Cast(m_Root.FindAnyWidget("ot_notif_text"));
		m_TimeLeft = Math.Max(0.5, duration);
		m_IsExitCountdown = isExitCountdown;
		m_Active = true;
		UpdateText(message);
		m_Root.Show(true);
		return true;
	}

	protected string OT_TranslateTokens(string input)
	{
		if (input == "" || input.IndexOf("#") < 0)
			return input;

		TStringArray words = new TStringArray;
		input.Split(" ", words);
		string outText = "";
		for (int i = 0; i < words.Count(); i++)
		{
			string tok = words.Get(i);
			if (tok.Length() > 1 && tok.Substring(0, 1) == "#")
				tok = Widget.TranslateString(tok);
			if (i > 0)
				outText = outText + " ";
			outText = outText + tok;
		}
		return outText;
	}

	protected void UpdateText(string message)
	{
		if (!m_Text)
			return;
		if (m_IsExitCountdown)
			m_Text.SetText(Widget.TranslateString("#STR_OT_SZ_LEAVING") + " " + Math.Ceil(m_TimeLeft).ToString() + Widget.TranslateString("#STR_OT_SZ_SECONDS"));
		else
			m_Text.SetText(OT_TranslateTokens(message));
	}

	bool IsExitCountdown()
	{
		return m_IsExitCountdown;
	}

	bool IsActive()
	{
		return m_Active;
	}

	void Update(float dt)
	{
		if (!m_Active)
			return;
		m_TimeLeft -= dt;
		if (m_TimeLeft <= 0.0)
		{
			Destroy();
			return;
		}
		if (m_IsExitCountdown)
			UpdateText("");
	}

	void Destroy()
	{
		m_Active = false;
		if (m_Root)
		{
			m_Root.Show(false);
			m_Root.Unlink();
			m_Root = null;
		}
	}
}

class OT_NotificationManager
{
	protected static ref OT_NotificationManager s_Instance;
	protected Widget m_ContainerRoot;
	protected Widget m_Spacer;
	protected Widget m_SzHudRoot;
	protected Widget m_SzAccent;
	protected TextWidget m_SzLabel;
	protected bool m_SzActive = false;
	protected float m_SzCountdown = 0.0;
	protected ref array<ref OT_NotificationEntry> m_Entries;

	void OT_NotificationManager()
	{
		m_Entries = new array<ref OT_NotificationEntry>;
	}

	static OT_NotificationManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new OT_NotificationManager();
		return s_Instance;
	}

	protected void EnsureContainer()
	{
		if (m_ContainerRoot && m_Spacer)
			return;
		if (!GetGame() || !GetGame().GetWorkspace())
			return;
		m_ContainerRoot = GetGame().GetWorkspace().CreateWidgets("OpenTrader/gui/layouts/OpenTraderNotificationsContainer.layout");
		if (m_ContainerRoot)
			m_Spacer = m_ContainerRoot.FindAnyWidget("ot_notif_spacer");
	}

	void AddMessage(string message, float duration = 4.0, bool isExitCountdown = false)
	{
		if (GetGame().IsDedicatedServer())
			return;
		EnsureContainer();
		if (!m_Spacer)
			return;

		if (isExitCountdown)
			ClearExitCountdown();

		while (m_Entries.Count() >= 6)
		{
			OT_NotificationEntry oldest = m_Entries.Get(0);
			if (oldest)
				oldest.Destroy();
			m_Entries.Remove(0);
		}

		OT_NotificationEntry entry = new OT_NotificationEntry();
		if (entry.Init(m_Spacer, message, duration, isExitCountdown))
			m_Entries.Insert(entry);
	}

	void ClearExitCountdown()
	{
		for (int i = m_Entries.Count() - 1; i >= 0; i--)
		{
			OT_NotificationEntry e = m_Entries.Get(i);
			if (e && e.IsExitCountdown())
			{
				e.Destroy();
				m_Entries.Remove(i);
			}
		}
	}

	protected void EnsureSafeZoneHUD()
	{
		if (m_SzHudRoot && m_SzLabel)
			return;
		if (!GetGame() || !GetGame().GetWorkspace())
			return;
		m_SzHudRoot = GetGame().GetWorkspace().CreateWidgets("OpenTrader/gui/layouts/OpenTraderSafeZoneHUD.layout");
		if (m_SzHudRoot)
		{
			m_SzAccent = m_SzHudRoot.FindAnyWidget("ot_sz_accent");
			m_SzLabel = TextWidget.Cast(m_SzHudRoot.FindAnyWidget("ot_sz_label"));
			m_SzHudRoot.Show(false);
		}
	}

	void SetSafeZoneHUD(bool inside, float exitCountdown)
	{
		if (GetGame().IsDedicatedServer())
			return;
		EnsureSafeZoneHUD();
		if (!m_SzHudRoot || !m_SzLabel)
			return;

		if (inside)
		{
			m_SzActive = true;
			m_SzCountdown = 0.0;
			m_SzLabel.SetText(Widget.TranslateString("#STR_OT_SZ_HUD_ACTIVE"));
			m_SzLabel.SetColor(ARGB(255, 106, 240, 164));
			if (m_SzAccent)
				m_SzAccent.SetColor(ARGB(255, 56, 198, 122));
			m_SzHudRoot.Show(true);
		}
		else if (exitCountdown > 0.0)
		{
			m_SzActive = false;
			m_SzCountdown = exitCountdown;
			m_SzLabel.SetText(Widget.TranslateString("#STR_OT_SZ_HUD_LEAVING") + " " + Math.Ceil(m_SzCountdown).ToString() + Widget.TranslateString("#STR_OT_SZ_SECONDS"));
			m_SzLabel.SetColor(ARGB(255, 248, 196, 86));
			if (m_SzAccent)
				m_SzAccent.SetColor(ARGB(255, 240, 168, 48));
			m_SzHudRoot.Show(true);
		}
		else
		{
			m_SzActive = false;
			m_SzCountdown = 0.0;
			m_SzHudRoot.Show(false);
		}
	}

	void Update(float dt)
	{
		if (!m_SzActive && m_SzCountdown > 0.0)
		{
			m_SzCountdown -= dt;
			if (m_SzCountdown <= 0.0)
			{
				m_SzCountdown = 0.0;
				if (m_SzHudRoot)
					m_SzHudRoot.Show(false);
			}
			else if (m_SzLabel)
			{
				m_SzLabel.SetText(Widget.TranslateString("#STR_OT_SZ_HUD_LEAVING") + " " + Math.Ceil(m_SzCountdown).ToString() + Widget.TranslateString("#STR_OT_SZ_SECONDS"));
			}
		}

		for (int i = m_Entries.Count() - 1; i >= 0; i--)
		{
			OT_NotificationEntry e = m_Entries.Get(i);
			if (!e)
			{
				m_Entries.Remove(i);
				continue;
			}
			e.Update(dt);
			if (!e.IsActive())
				m_Entries.Remove(i);
		}
	}
}
