modded class DayZGame
{
	protected ref OT_CatalogStore m_OT_Catalog;

	OT_CatalogStore OT_GetCatalog()
	{
		if (!m_OT_Catalog)
			m_OT_Catalog = new OT_CatalogStore();
		return m_OT_Catalog;
	}

	bool OT_InSafezoneRadius(vector pos)
	{
		if (!m_OT_Catalog || !m_OT_Catalog.Markers)
			return false;

		int count = m_OT_Catalog.Markers.Count();
		for (int i = 0; i < count; i++)
		{
			OT_MarkerDef m = m_OT_Catalog.Markers.Get(i);
			if (!m || m.SafezoneRadius < 1)
				continue;
			float r = m.SafezoneRadius;
			if (vector.DistanceSq(pos, m.Position) <= r * r)
				return true;
		}
		return false;
	}
}
