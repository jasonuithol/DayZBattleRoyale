// The view from the plane, as one of the player's own camera modes rather than a separate
// scripted camera (switching a 'staticcamera' off in gameplay left the player's view stuck).
//
// It borrows the unconscious camera's slot instead of registering a new camera type:
// registering one (id 120) crashed the client to desktop. Nobody on the plane is
// unconscious, and the slot behaves exactly as vanilla whenever BR_Plane.s_View is off.
//
// The camera sits relative to the plane (its owner transform is overridden to the plane's),
// orbiting it with the mouse, while the character waits in the lobby.
modded class DayZPlayerCamera1stPersonUnconscious
{
	static const float BR_DISTANCE = 75;   // m from the plane
	static const float BR_ABOVE = 8;
	static const float BR_WATCH_DISTANCE = 5;  // m from a watched player
	static const float BR_WATCH_ABOVE = 1;

	protected float m_BR_Yaw;
	protected float m_BR_Pitch = -15;

	override void OnUpdate(float pDt, out DayZPlayerCameraResult pOutResult)
	{
		bool watching = BR_Watch.s_On && !BR_Plane.s_View;
		if (!BR_Plane.s_View && !watching)
		{
			super.OnUpdate(pDt, pOutResult);
			return;
		}

		StdFovUpdate(pDt, pOutResult);

		vector aim = m_pInput.GetAimChange();
		m_BR_Yaw += aim[0] * Math.RAD2DEG;
		m_BR_Pitch = Math.Clamp(m_BR_Pitch + aim[1] * Math.RAD2DEG, -70, 30);

		// the plane's frame: at the plane, facing where it flies; or, watching a player, at
		// their head, the orbit north-up (the mouse turns it round them)
		vector forward = BR_Plane.s_Vel;
		forward[1] = 0;
		if (watching || forward.Length() < 0.1)
			forward = "0 0 1";
		vector owner[4];
		Math3D.DirectionAndUpMatrix(forward.Normalized(), "0 1 0", owner);
		float distance = BR_DISTANCE;
		float above = BR_ABOVE;
		if (watching)
		{
			owner[3] = BR_Watch.Target() + "0 1.6 0";
			distance = BR_WATCH_DISTANCE;
			above = BR_WATCH_ABOVE;
		}
		else
			owner[3] = BR_SeenPlane();
		for (int i = 0; i < 4; i++)
			pOutResult.m_OwnerTM[i] = owner[i];
		pOutResult.m_bOwnerTMOverride = true;

		// the camera in that frame: out behind along the orbit, looking at the plane
		vector rot[4];
		Math3D.YawPitchRollMatrix(Vector(m_BR_Yaw, m_BR_Pitch, 0), rot);
		for (int j = 0; j < 3; j++)
			pOutResult.m_CameraTM[j] = rot[j];
		pOutResult.m_CameraTM[3] = rot[2] * -distance + Vector(0, above, 0);

		pOutResult.m_fPositionModelSpace = 1.0;
		pOutResult.m_fUseHeading = 0.0;
		pOutResult.m_fDistance = 0.0;
		pOutResult.m_iDirectBone = -1;
		pOutResult.m_iDirectBoneMode = 0;
		pOutResult.m_fInsideCamera = 0.0;
		pOutResult.m_fIgnoreParentRoll = 0;
		pOutResult.m_fIgnoreParentPitch = 0;
		pOutResult.m_fIgnoreParentYaw = 0;
		pOutResult.m_bUpdateEveryFrame = true;
		pOutResult.m_CollisionIgnoreEntity = m_pPlayer;
	}
}

// The plane this game actually shows: Expansion's plane flies on its own here, and if this
// game was still loading at take-off it starts late and trails the server's position. The
// camera follows the one nearest the server's position, so it's always behind the plane
// the player sees.
vector BR_SeenPlane()
{
	vector where = BR_Plane.Now();
	map<int, ExpansionAirdropPlaneBase> planes = ExpansionAirdropPlaneBase.s_Expansion_AirdropPlanes;
	float best = 2000;
	vector seen = where;
	for (int i = 0; i < planes.Count(); i++)
	{
		ExpansionAirdropPlaneBase plane = planes.GetElement(i);
		if (!plane)
			continue;
		float d = vector.Distance(plane.GetPosition(), where);
		if (d < best)
		{
			best = d;
			seen = plane.GetPosition();
		}
	}
	return seen;
}

modded class DayZPlayerCameras
{
	// straight in and straight out of the plane view: no blend across the kilometres between
	// the plane and the character
	override static float OnCameraChange(DayZPlayer pPlayer, int pFrom, int pTo)
	{
		if ((pFrom == DAYZCAMERA_1ST_UNCONSCIOUS || pTo == DAYZCAMERA_1ST_UNCONSCIOUS) && (BR_Plane.ViewRecent() || BR_Watch.Recent()))
			return 0;
		return super.OnCameraChange(pPlayer, pFrom, pTo);
	}
}

// the plane's camera mode while riding it or watching a player (the jump's third person is
// the Parachutes mod's, under this)
modded class PlayerBase
{
	override int CameraHandler(int pCameraMode)
	{
		if (GetGame().GetPlayer() == this && (BR_Plane.s_View || BR_Watch.s_On))
			return DayZPlayerCameras.DAYZCAMERA_1ST_UNCONSCIOUS;
		return super.CameraHandler(pCameraMode);
	}
}
