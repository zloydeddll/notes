// $profile:Notes/settings.json (server only). Written with the defaults on the first start;
// a missing field keeps its default. Edit it with the server stopped.
class Notes_Settings
{
	static const string DIR = "$profile:Notes";
	static const string FILE = "$profile:Notes/settings.json";

	int Version;                     // settings format (0 = before it existed); brought up to date on load
	int MaxChars = 500;              // letters in one note
	int LifetimeDays = 14;           // how long a note stays on a tree; 0 = use types.xml lifetime
	bool AllowTakeDown = true;       // anyone may take a note off a tree (it becomes a sheet again)
	float MinSpacing = 0.3;          // metres between two notes, so a tree cannot be plastered over
	float PinSurfaceOffset = 0.01;   // off the wall / bark

	protected static ref Notes_Settings s_Instance;

	static Notes_Settings Get()
	{
		if (!s_Instance)
			s_Instance = LoadFromFile();
		return s_Instance;
	}

	static Notes_Settings LoadFromFile()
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
		// the orientation fields of version 1 (PinPitch, PinRoll, PinYawOffset) are gone: the sheet is laid
		// flat by the model's own box now; the file is rewritten without them
		settings.Version = 3;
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
	}
};
