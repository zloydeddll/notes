// Sheet in hands: write (or add to) the note. The text comes from the server, then the window opens.
// All the actions here work at the start of the action (OnStart*), not on the animation event
// (OnExecute*): the vanilla sheet in hands may not play the "press" animation to its end, and then
// OnExecute never came and nothing happened.
class ActionNotesWrite : ActionSingleUseBase
{
	void ActionNotesWrite()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_PRESS_TRIGGER;
		m_CommandUIDProne = DayZPlayerConstants.CMD_ACTIONFB_PRESS_TRIGGER;
		m_Text = "Написать записку";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINonRuined();
		m_ConditionTarget = new CCTNone();
	}

	override bool HasTarget()
	{
		return false;
	}

	override bool HasProneException()
	{
		return true;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		Notes_Paper paper = Notes_Paper.Cast(item);
		if (!paper || paper.Notes_IsSigned())
			return false;   // a signed note is final
		if (paper.Notes_HasText())
			m_Text = "Изменить записку";
		else
			m_Text = "Написать записку";
		return true;
	}

	override void OnStartClient(ActionData action_data)
	{
		super.OnStartClient(action_data);
		Print("[Notes] client: write requested");
		Notes_Net.Send(action_data.m_Player, action_data.m_MainItem, Notes_A.GET_WRITE, "");
	}
};

// Sheet in hands: read it.
class ActionNotesReadPaper : ActionSingleUseBase
{
	void ActionNotesReadPaper()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_PRESS_TRIGGER;
		m_CommandUIDProne = DayZPlayerConstants.CMD_ACTIONFB_PRESS_TRIGGER;
		m_Text = "Прочитать записку";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINonRuined();
		m_ConditionTarget = new CCTNone();
	}

	override bool HasTarget()
	{
		return false;
	}

	override bool HasProneException()
	{
		return true;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		Notes_Paper paper = Notes_Paper.Cast(item);
		return paper && paper.Notes_HasText();
	}

	override void OnStartClient(ActionData action_data)
	{
		super.OnStartClient(action_data);
		Print("[Notes] client: read requested");
		Notes_Net.Send(action_data.m_Player, action_data.m_MainItem, Notes_A.GET_READ, "");
	}
};

// Written sheet in hands: pin it where the player looks (a wall, a tree, a fence, the ground...).
// The client finds the spot (camera ray) and sends it; the server checks it with its own ray.
class ActionNotesPin : ActionSingleUseBase
{
	void ActionNotesPin()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
		m_Text = "Прикрепить записку";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINonRuined();
		m_ConditionTarget = new CCTNone();
	}

	override bool HasTarget()
	{
		return false;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		Notes_Paper paper = Notes_Paper.Cast(item);
		if (!paper || !paper.Notes_HasText())
			return false;
		// the server has no camera: it checks the spot when it arrives (Notes_Server.Pin)
		if (GetGame().IsDedicatedServer())
			return true;
		vector pos;
		vector normal;
		return Notes_Aim.Find(player, pos, normal);
	}

	override void OnStartClient(ActionData action_data)
	{
		super.OnStartClient(action_data);
		vector pos;
		vector normal;
		if (Notes_Aim.Find(action_data.m_Player, pos, normal, true))
			Notes_Net.Send(action_data.m_Player, action_data.m_MainItem, Notes_A.PIN, Notes_Aim.PackSpot(pos, normal));
	}
};

// Looking at a pinned note: read it.
class ActionNotesReadPinned : ActionInteractBase
{
	void ActionNotesReadPinned()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
		m_Text = "Прочитать записку";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone();
		m_ConditionTarget = new CCTObject(UAMaxDistances.DEFAULT);
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		return Notes_PinnedNote.Cast(target.GetObject()) != null;
	}

	override void OnStartClient(ActionData action_data)
	{
		super.OnStartClient(action_data);
		Notes_Net.Send(action_data.m_Player, action_data.m_Target.GetObject(), Notes_A.GET_READ, "");
	}
};

// Looking at a pinned note: take it down (it becomes a sheet in hands / inventory again).
class ActionNotesTakeDown : ActionInteractBase
{
	void ActionNotesTakeDown()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_PICKUP_HANDS;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
		m_Text = "Снять записку";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone();
		m_ConditionTarget = new CCTObject(UAMaxDistances.DEFAULT);
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		Notes_PinnedNote note = Notes_PinnedNote.Cast(target.GetObject());
		return note && note.m_NotesCanTake;
	}

	override void OnStartServer(ActionData action_data)
	{
		super.OnStartServer(action_data);
		if (Notes_Server.Get())
			Notes_Server.Get().TakeDown(action_data.m_Player, Notes_PinnedNote.Cast(action_data.m_Target.GetObject()));
	}
};

modded class ActionConstructor
{
	override void RegisterActions(TTypenameArray actions)
	{
		super.RegisterActions(actions);
		actions.Insert(ActionNotesWrite);
		actions.Insert(ActionNotesReadPaper);
		actions.Insert(ActionNotesPin);
		actions.Insert(ActionNotesReadPinned);
		actions.Insert(ActionNotesTakeDown);
	}
};
