// RPC id of the mod ("NOTE" in ASCII); every message of the mod goes through it
const int NOTES_RPC = 1313821765;

// What a message means. Client -> server: GET_READ, GET_WRITE, SAVE, PIN, TO_KPK. Server -> client: SHOW_*.
// The text of a note travels only when someone opens it: nothing is synced to clients in advance.
class Notes_A
{
	static const int GET_READ = 1;    // send me the text to read (sheet in hands or note on a tree)
	static const int GET_WRITE = 2;   // send me the text of the sheet in my hands to edit it
	static const int SAVE = 3;        // payload: the new text of the sheet in my hands
	static const int TO_KPK = 5;      // copy the note I am reading into my KPK's "Заметки" (KPK mod only)
	static const int PIN = 4;         // payload: "x y z nx ny nz", the spot I look at and its surface normal
	static const int SHOW_READ = 10;  // payload: the text
	static const int SHOW_WRITE = 11; // payload: "<max letters>\n<text>"
};
