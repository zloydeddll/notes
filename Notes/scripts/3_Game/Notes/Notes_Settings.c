// $profile:Notes/settings.json (server only). Written with the defaults on the first start;
// a missing field keeps its default. Edit it with the server stopped.
class Notes_Settings
{
	static const string DIR = "$profile:Notes";
	static const string FILE = "$profile:Notes/settings.json";

	int MaxChars = 500;              // letters in one note
	int LifetimeDays = 14;           // how long a note stays on a tree; 0 = use types.xml lifetime
	bool AllowTakeDown = true;       // anyone may take a note off a tree (it becomes a sheet again)
	float MinSpacing = 0.3;          // metres between two notes, so a tree cannot be plastered over
	// how the sheet hangs on the trunk; tune here if the model sits wrong, no rebuild needed
	float PinHeight = 1.5;           // above the player's feet
	float PinSurfaceOffset = 0.01;   // off the bark
	float PinPitch = -90;            // the vanilla sheet lies flat: stand it up
	float PinRoll = 0;
	float PinYawOffset = 0;

	protected static ref Notes_Settings s_Instance;

	static Notes_Settings Get()
	{
		if (!s_Instance)
			s_Instance = Load();
		return s_Instance;
	}

	static Notes_Settings Load()
	{
		Notes_Settings settings = new Notes_Settings();
		if (!FileExist(DIR))
			MakeDirectory(DIR);
		if (FileExist(FILE))
		{
			string error;
			if (!JsonFileLoader<Notes_Settings>.LoadFile(FILE, settings, error))
			{
				// keep the broken file for the admin to fix, run on the defaults
				Print("[Notes] !!! settings.json has an error, defaults are used: " + error);
				return new Notes_Settings();
			}
		}
		settings.Clamp();
		JsonFileLoader<Notes_Settings>.JsonSaveFile(FILE, settings);
		return settings;
	}

	protected void Clamp()
	{
		MaxChars = Math.Clamp(MaxChars, 10, 2000);
		if (LifetimeDays < 0)
			LifetimeDays = 0;
		MinSpacing = Math.Clamp(MinSpacing, 0, 5);
		PinHeight = Math.Clamp(PinHeight, 0.3, 2.5);
	}
};
