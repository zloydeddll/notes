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

	// The surface normal at a spot, from four rays parallel to the look ray, shifted 4 cm left / right /
	// up / down. The hit points span the surface: left-right gives a line along it, up-down another,
	// their cross product is the normal. RaycastRV's own "normal" is the ray direction, and the old
	// fallback "towards the eye" is what turned the note to face the player.
	// ok is false when the surface could not be measured (an edge, a thin branch).
	static vector SurfaceNormal(PlayerBase player, vector eye, vector spot, out bool ok)
	{
		ok = false;
		vector dir = spot - eye;
		float len = dir.Length();
		dir.Normalize();
		vector side = dir * vector.Up;
		if (side.Length() < 0.01)
			side = dir * vector.Aside;   // looking straight down / up
		side.Normalize();
		vector across = side * dir;
		across.Normalize();

		vector sideStep = side * 0.04;
		vector upStep = across * 0.04;
		vector sideBack = sideStep * -1;
		vector upBack = upStep * -1;
		vector pL;
		vector pR;
		vector pU;
		vector pD;
		if (!OffsetRay(player, eye, dir, len, sideBack, pL))
			return FallbackNormal(eye, spot);
		if (!OffsetRay(player, eye, dir, len, sideStep, pR))
			return FallbackNormal(eye, spot);
		if (!OffsetRay(player, eye, dir, len, upStep, pU))
			return FallbackNormal(eye, spot);
		if (!OffsetRay(player, eye, dir, len, upBack, pD))
			return FallbackNormal(eye, spot);

		// every point must lie near the aimed spot, or a ray slipped past an edge
		float far = 0.25;
		if (vector.Distance(pL, spot) > far || vector.Distance(pR, spot) > far || vector.Distance(pU, spot) > far || vector.Distance(pD, spot) > far)
			return FallbackNormal(eye, spot);

		vector normal = (pR - pL) * (pU - pD);
		if (normal.Length() < 0.000001)
			return FallbackNormal(eye, spot);
		ok = true;
		return FaceTowards(normal, eye - spot);
	}

	// one ray parallel to the look ray, shifted by offset, a little longer than the distance to the spot
	protected static bool OffsetRay(PlayerBase player, vector eye, vector dir, float len, vector offset, out vector hit)
	{
		vector n;
		Object o;
		return SurfaceRay(player, eye + offset, eye + offset + dir * (len + 0.3), hit, n, o);
	}

	// unknown surface: treat it as an upright wall facing the player (horizontal, never tilted)
	static vector FallbackNormal(vector eye, vector spot)
	{
		vector n = eye - spot;
		n[1] = 0;
		if (n.Length() < 0.001)
			return vector.Up;
		n.Normalize();
		return n;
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
