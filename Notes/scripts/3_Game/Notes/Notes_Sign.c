// Signature strokes as a short string: strokes are separated by "|", every point is two letters of
// ALPHABET (x and y in 0..63 of the signature box). ~2 bytes a point, so a signature is a few hundred
// bytes and travels with the note text.
class Notes_Sign
{
	static const string ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-";
	static const int GRID = 64;
	static const int MAX_BYTES = 1500;   // ~700 points
	static const int TITLE_CHARS = 40;

	static string Letter(int v)
	{
		v = Math.Clamp(v, 0, GRID - 1);
		return ALPHABET.Substring(v, 1);
	}

	static int Value(string letter)
	{
		return ALPHABET.IndexOf(letter);
	}

	// points 0..1 of the box -> two letters
	static string Point(float x, float y)
	{
		int ix = Math.Round(x * (GRID - 1));
		int iy = Math.Round(y * (GRID - 1));
		return Letter(ix) + Letter(iy);
	}

	// a signature from a client: right letters only, not too long, at least one line
	static bool IsValid(string strokes)
	{
		int len = strokes.Length();
		if (len < 4 || len > MAX_BYTES)
			return false;
		int points = 0;
		bool hasLine = false;
		string firstPoint;
		for (int i = 0; i < len;)
		{
			string c = strokes.Substring(i, 1);
			if (c == "|")
			{
				if (points == 0)
					return false;
				points = 0;
				i++;
				continue;
			}
			if (i + 1 >= len || Value(c) < 0 || Value(strokes.Substring(i + 1, 1)) < 0)
				return false;
			string point = strokes.Substring(i, 2);
			if (points == 0)
				firstPoint = point;
			else if (point != firstPoint)
				hasLine = true;
			points++;
			i += 2;
		}
		return points > 0 && hasLine;
	}

	// the strokes as lists of points 0..1 (x, y, x, y, ...)
	static void Decode(string strokes, array<ref array<float>> result)
	{
		result.Clear();
		array<string> parts = new array<string>();
		strokes.Split("|", parts);
		foreach (string part : parts)
		{
			int n = part.Length() / 2;
			if (n < 1)
				continue;
			array<float> pts = new array<float>();
			for (int k = 0; k < n; k++)
			{
				int vx = Value(part.Substring(k * 2, 1));
				int vy = Value(part.Substring(k * 2 + 1, 1));
				if (vx < 0 || vy < 0)
					continue;
				pts.Insert(vx / (GRID - 1.0));
				pts.Insert(vy / (GRID - 1.0));
			}
			result.Insert(pts);
		}
	}
};
