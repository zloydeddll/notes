// Where the player looks: one ray from the camera, the first surface within reach of the head.
// The action asks every frame while a written sheet is in hands, so the answer is cached for 0.1 s.
class Notes_Aim
{
	static const float REACH = 2.0;   // metres from the head to the spot (the server allows a little more)
	protected static int s_CheckedAt = -1000;
	protected static bool s_Found;
	protected static vector s_Pos;
	protected static vector s_Normal;

	static bool Find(PlayerBase player, out vector pos, out vector normal, bool fresh = false)
	{
		int now = GetGame().GetTime();
		if (fresh || now - s_CheckedAt > 100)
		{
			s_CheckedAt = now;
			s_Found = CastRay(player, s_Pos, s_Normal);
		}
		pos = s_Pos;
		normal = s_Normal;
		return s_Found;
	}

	protected static bool CastRay(PlayerBase player, out vector pos, out vector normal)
	{
		if (!player)
			return false;
		vector cam = GetGame().GetCurrentCameraPosition();
		vector dir = GetGame().GetCurrentCameraDirection();
		vector head = NotesHeadPos(player);
		// the 3rd person camera sits behind the player: the ray is long, the reach is counted from the head
		vector hitPos;
		vector hitNormal;
		Object hitObject;
		if (!SurfaceRay(player, cam, cam + dir * (REACH + 4), hitPos, hitNormal, hitObject))
			return false;
		if (vector.Distance(head, hitPos) > REACH)
			return false;
		if (!CanHoldNote(hitObject))
			return false;
		pos = hitPos;
		normal = FaceTowards(hitNormal, head - hitPos);
		return true;
	}

	// first surface on the ray that is not the player and not something the player carries (the sheet
	// in hands sits right in front of the camera and stopped every ray before)
	static bool SurfaceRay(PlayerBase player, vector from, vector to, out vector hitPos, out vector hitNormal, out Object hitObject)
	{
		vector dir = to - from;
		dir.Normalize();
		vector begin = from;
		int hitComp;
		set<Object> hits = new set<Object>();
		EntityAI entity;
		for (int attempt = 0; attempt < 4; attempt++)
		{
			hits.Clear();
			if (!DayZPhysics.RaycastRV(begin, to, hitPos, hitNormal, hitComp, hits, null, player, true, false, ObjIntersectView, 0.0))
				return false;
			hitObject = null;
			if (hits.Count() > 0)
				hitObject = hits.Get(0);
			entity = EntityAI.Cast(hitObject);
			if (!entity || entity.GetHierarchyRootPlayer() != player)
				return true;
			begin = hitPos + dir * 0.05;
		}
		return false;
	}

	static vector NotesHeadPos(PlayerBase player)
	{
		int bone = player.GetBoneIndexByName("Head");
		if (bone >= 0)
			return player.GetBonePositionWS(bone);
		return player.GetPosition() + Vector(0, 1.6, 0);
	}

	// The surface normal at a spot: RaycastRV gives the ray direction, not the normal, so two more rays
	// a few centimetres beside the spot give three points of the surface. Falls back to facing the eye.
	static vector SurfaceNormal(PlayerBase player, vector eye, vector spot)
	{
		vector dir = spot - eye;
		dir.Normalize();
		vector back = dir * -1;
		// two directions across the ray
		vector side = dir * vector.Up;
		if (side.Length() < 0.01)
			side = dir * vector.Aside;
		side.Normalize();
		vector across = side * dir;
		across.Normalize();

		vector p1;
		vector p2;
		vector n1;
		Object o1;
		float step = 0.08;
		if (!SurfaceRay(player, eye, spot + side * step + dir * 0.3, p1, n1, o1))
			return back;
		if (!SurfaceRay(player, eye, spot + across * step + dir * 0.3, p2, n1, o1))
			return back;
		// the side rays must land on the same surface (not past an edge)
		if (vector.Distance(p1, spot) > step * 3 || vector.Distance(p2, spot) > step * 3)
			return back;
		vector normal = (p1 - spot) * (p2 - spot);
		if (normal.Length() < 0.000001)
			return back;
		return FaceTowards(normal, eye - spot);
	}

	// what a note can be pinned to: the ground and anything that does not move or walk away
	static bool CanHoldNote(Object o)
	{
		if (!o)
			return true;
		if (o.IsMan() || o.IsTransport())
			return false;
		if (ItemBase.Cast(o))
			return false;   // loose items, other notes, tents, barrels...
		return true;
	}

	// a unit normal pointing to the player's side of the surface
	static vector FaceTowards(vector normal, vector toPlayer)
	{
		if (normal.Length() < 0.01)
			normal = toPlayer;
		normal.Normalize();
		if (vector.Dot(normal, toPlayer) < 0)
			normal = normal * -1;
		return normal;
	}

	static string PackSpot(vector pos, vector normal)
	{
		return string.Format("%1 %2 %3 %4 %5 %6", pos[0], pos[1], pos[2], normal[0], normal[1], normal[2]);
	}

	static bool UnpackSpot(string text, out vector pos, out vector normal)
	{
		array<string> parts = new array<string>();
		text.Split(" ", parts);
		if (parts.Count() != 6)
			return false;
		pos = Vector(parts[0].ToFloat(), parts[1].ToFloat(), parts[2].ToFloat());
		normal = Vector(parts[3].ToFloat(), parts[4].ToFloat(), parts[5].ToFloat());
		return true;
	}
};
