// The sheet on screen: read mode (text only) or write mode (field + "Сохранить").
// Built once and only shown again afterwards (KPK found that building windows anew on every open makes
// the engine refuse new text widgets after a few opens). Updates only while it is open.
class Notes_Menu extends UIScriptedMenu
{
	protected static ref Notes_Menu s_Instance;

	protected TextWidget m_Title;
	protected TextWidget m_Counter;
	protected Widget m_Box;
	protected EditBoxWidget m_Input;
	protected MultilineTextWidget m_Lines;
	protected ButtonWidget m_Save;
	protected ButtonWidget m_Close;
	protected ButtonWidget m_ToKPK;
	protected TextWidget m_SaveLabel;
	protected TextWidget m_CloseLabel;
	protected ref Notes_TextBox m_TextBox;

	protected Notes_Base m_Target;
	protected bool m_Write;
	protected int m_MaxChars = 500;
	protected string m_Pending;
	protected float m_SyncTime;
	protected int m_LastCount = -1;

	static void Open(Notes_Base target, bool write, string text, int maxChars)
	{
		if (!s_Instance)
			s_Instance = new Notes_Menu();
		s_Instance.m_Target = target;
		s_Instance.m_Write = write;
		s_Instance.m_MaxChars = maxChars;
		s_Instance.m_Pending = text;
		if (s_Instance.layoutRoot && s_Instance.IsVisibleMenu())
			s_Instance.FillSheet();
		else
			GetGame().GetUIManager().ShowScriptedMenu(s_Instance, null);
	}

	static void CloseIfOpen()
	{
		if (s_Instance && s_Instance.IsVisibleMenu())
			GetGame().GetUIManager().HideScriptedMenu(s_Instance);
	}

	// leaving the server: the kept window goes away
	static void Shutdown()
	{
		CloseIfOpen();
		if (s_Instance && s_Instance.layoutRoot)
		{
			s_Instance.layoutRoot.Unlink();
			s_Instance.layoutRoot = null;
		}
		s_Instance = null;
	}

	protected bool IsVisibleMenu()
	{
		return GetGame().GetUIManager().GetMenu() == this;
	}

	override Widget Init()
	{
		if (layoutRoot)
			return layoutRoot;
		layoutRoot = GetGame().GetWorkspace().CreateWidgets("Notes/gui/layouts/notes_menu.layout");
		if (!layoutRoot)
		{
			Print("[Notes] !!! notes_menu.layout not found");
			return null;
		}
		m_Title = TextWidget.Cast(layoutRoot.FindAnyWidget("title"));
		m_Counter = TextWidget.Cast(layoutRoot.FindAnyWidget("counter"));
		m_Box = layoutRoot.FindAnyWidget("box");
		m_Input = EditBoxWidget.Cast(layoutRoot.FindAnyWidget("input"));
		m_Lines = MultilineTextWidget.Cast(layoutRoot.FindAnyWidget("lines"));
		m_Save = ButtonWidget.Cast(layoutRoot.FindAnyWidget("save"));
		m_Close = ButtonWidget.Cast(layoutRoot.FindAnyWidget("close"));
		m_ToKPK = ButtonWidget.Cast(layoutRoot.FindAnyWidget("kpk"));
		TextWidget kpkLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("kpk_label"));
		if (kpkLabel)
			kpkLabel.SetText("В КПК");
		m_SaveLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("save_label"));
		m_CloseLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("close_label"));
		if (m_SaveLabel)
			m_SaveLabel.SetText("СОХРАНИТЬ");
		m_TextBox = new Notes_TextBox(m_Input, m_Lines);
		return layoutRoot;
	}

	// puts the pending text into the window for the current mode
	protected void FillSheet()
	{
		if (!layoutRoot)
			return;
		m_LastCount = -1;
		if (m_Write)
		{
			m_Title.SetText("ЗАПИСКА");
			m_CloseLabel.SetText("ОТМЕНА");
			m_Save.Show(true);
			m_ToKPK.Show(false);
			m_Input.Show(true);
			m_Counter.Show(true);
			m_TextBox.Reset(m_Pending, m_MaxChars);
			SetFocus(m_Input);
			m_SyncTime = 1;   // draw right away
		}
		else
		{
			m_Title.SetText("ЗАПИСКА");
			m_CloseLabel.SetText("ЗАКРЫТЬ");
			m_Save.Show(false);
			// "В КПК" only with the KPK mod on the server
#ifdef KPK
			m_ToKPK.Show(true);
#else
			m_ToKPK.Show(false);
#endif
			m_Input.Show(false);
			m_Counter.Show(false);
			SetFocus(null);
			m_Lines.SetText(m_Pending);
		}
	}

	override void OnShow()
	{
		super.OnShow();
		if (layoutRoot)
			layoutRoot.Show(true);
		FillSheet();
		GetGame().GetMission().AddActiveInputExcludes({"menu"});
		GetGame().GetInput().ChangeGameFocus(1);
		GetGame().GetUIManager().ShowUICursor(true);
		if (GetGame().GetMission().GetHud())
			GetGame().GetMission().GetHud().Show(false);
	}

	override void OnHide()
	{
		super.OnHide();
		SetFocus(null);
		if (layoutRoot)
			layoutRoot.Show(false);
		GetGame().GetMission().RemoveActiveInputExcludes({"menu"}, true);
		GetGame().GetInput().ResetGameFocus();
		GetGame().GetUIManager().ShowUICursor(false);
		if (GetGame().GetMission().GetHud())
			GetGame().GetMission().GetHud().Show(true);
		m_Target = null;
	}

	override void Update(float timeslice)
	{
		super.Update(timeslice);

		// the "menu" input exclude can swallow UAUIBack, so the Escape key itself is read too
		if (GetUApi().GetInputByID(UAUIBack).LocalPress() || KeyState(KeyCode.KC_ESCAPE))
		{
			ClearKey(KeyCode.KC_ESCAPE);
			CloseIfOpen();
			return;
		}

		// the sheet left the hands / the note was taken down while open
		if (!m_Target)
		{
			CloseIfOpen();
			return;
		}

		if (!m_Write)
			return;

		// the field is redrawn ~30 times a second, not every frame
		m_SyncTime += timeslice;
		if (m_SyncTime < 0.033)
			return;
		m_SyncTime = 0;
		m_TextBox.Sync(BoxChars(), GetFocus() == m_Input);
		int count = m_TextBox.Length();
		if (count != m_LastCount)
		{
			m_LastCount = count;
			m_Counter.SetText(count.ToString() + " / " + m_MaxChars.ToString());
		}
	}

	// letters of the 15 px text that fit in one line of the box (~9.6 px a letter at 1080 lines)
	protected int BoxChars()
	{
		if (!m_Box)
			return 0;
		float bw, bh;
		m_Box.GetScreenSize(bw, bh);
		if (bw <= 4)
			return 0;
		int sw, sh;
		GetScreenSize(sw, sh);
		if (sh <= 0)
			sh = 1080;
		float charW = 9.6 * sh / 1080.0;
		int chars = bw * 0.92 / charW;
		if (chars < 4)
			chars = 4;
		return chars;
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w == m_Close)
		{
			CloseIfOpen();
			return true;
		}
		if (w == m_ToKPK && !m_Write)
		{
			if (m_Target)
				Notes_Net.Send(GetGame().GetPlayer(), m_Target, Notes_A.TO_KPK, "");
			m_ToKPK.Show(false);   // one press is enough; the server answers with a notification
			return true;
		}
		if (w == m_Save && m_Write)
		{
			if (m_Target)
				Notes_Net.Send(GetGame().GetPlayer(), m_Target, Notes_A.SAVE, m_TextBox.GetText());
			CloseIfOpen();
			return true;
		}
		return super.OnClick(w, x, y, button);
	}
};

// The text from the server opens the window. A subclass, not a "modded class": a modded class must sit
// in the same script module as the original (Notes_ClientUI is in 4_World), MissionGameplay installs it.
class Notes_MenuUI extends Notes_ClientUI
{
	override void OnServerText(Notes_Base target, int action, string text)
	{
		Print("[Notes] client: answer " + action + " from the server, opening the window");
		if (action == Notes_A.SHOW_READ)
		{
			Notes_Menu.Open(target, false, text, 0);
			return;
		}
		if (action == Notes_A.SHOW_WRITE)
		{
			int nl = text.IndexOf("\n");
			if (nl < 0)
				return;
			int maxChars = text.Substring(0, nl).ToInt();
			Notes_Menu.Open(target, true, text.Substring(nl + 1, text.Length() - nl - 1), maxChars);
		}
	}
};
