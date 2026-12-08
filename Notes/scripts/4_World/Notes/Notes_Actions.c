// Sheet in hands: write (or add to) the note. The text comes from the server, then the window opens.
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
		if (!paper)
			return false;
		if (paper.Notes_HasText())
			m_Text = "Изменить записку";
		else
			m_Text = "Написать записку";
		return true;
	}

	override void OnExecuteClient(ActionData action_data)
	{
		super.OnExecuteClient(action_data);
		Notes_Net.Send(action_data.m_MainItem, Notes_A.GET_WRITE, "");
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

	override void OnExecuteClient(ActionData action_data)
	{
		super.OnExecuteClient(action_data);
		Notes_Net.Send(action_data.m_MainItem, Notes_A.GET_READ, "");
	}
};

// Written sheet in hands, looking at a tree: nail it to the trunk.
class ActionNotesPin : ActionSingleUseBase
{
	void ActionNotesPin()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
		m_Text = "Прибить записку к дереву";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINonRuined();
		m_ConditionTarget = new CCTTree(UAMaxDistances.DEFAULT);
	}

	override bool HasTarget()
	{
		return true;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		Notes_Paper paper = Notes_Paper.Cast(item);
		if (!paper || !paper.Notes_HasText())
			return false;
		Object tree = target.GetObject();
		return tree && tree.IsTree();
	}

	override void OnExecuteServer(ActionData action_data)
	{
		super.OnExecuteServer(action_data);
		if (Notes_Server.Get())
			Notes_Server.Get().Pin(action_data.m_Player, Notes_Paper.Cast(action_data.m_MainItem), action_data.m_Target.GetObject());
	}
};

// Looking at a note on a tree: read it.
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

	override void OnExecuteClient(ActionData action_data)
	{
		super.OnExecuteClient(action_data);
		Notes_Net.Send(action_data.m_Target.GetObject(), Notes_A.GET_READ, "");
	}
};

// Looking at a note on a tree: take it down (it becomes a sheet in hands / inventory again).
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

	override void OnExecuteServer(ActionData action_data)
	{
		super.OnExecuteServer(action_data);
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
