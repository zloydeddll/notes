// RPC id of the mod ("NOTE" in ASCII); every message of the mod goes through it
const int NOTES_RPC = 1313821765;

// What a message means. Client -> server: GET_READ, GET_WRITE, SAVE, PIN, TO_KPK, GET_META, SIGN. Server -> client: SHOW_*.
// The text of a note travels only when someone opens it: nothing is synced to clients in advance.
class Notes_A
{
	static const int GET_READ = 1;    // send me the text to read (sheet in hands or note on a tree)
	static const int GET_WRITE = 2;   // send me the text of the sheet in my hands to edit it
	static const int SAVE = 3;        // payload: "<title>\n<text>" of the sheet in my hands
	static const int GET_META = 6;    // send me the title and the signer (inventory name / description)
	static const int SIGN = 7;        // payload: "<title>\n<strokes>\n<text>": save and sign, no edits after
	static const int TO_KPK = 5;      // copy the note I am reading into my KPK's "Заметки" (KPK mod only)
	static const int PIN = 4;         // payload: "x y z nx ny nz", the spot I look at and its surface normal
	static const int SHOW_READ = 10;  // payload: "<title>\n<signer>\n<strokes>\n<text>"
	static const int SHOW_WRITE = 11; // payload: "<max letters>\n<title>\n<text>"
	static const int SHOW_META = 12;  // payload: "<title>\n<signer>"
};

class Notes_Str
{
	// first line of text (up to "\n"); the rest after it goes to rest
	static string TakeLine(string text, out string rest)
	{
		int nl = text.IndexOf("\n");
		if (nl < 0)
		{
			rest = "";
			return text;
		}
		rest = text.Substring(nl + 1, text.Length() - nl - 1);
		return text.Substring(0, nl);
	}
};
