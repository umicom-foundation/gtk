/*-----------------------------------------------------------------------------
 * Umicom GTK
 * File: gdk/gdkembeddedfontprivate.h
 *
 * PURPOSE:
 *   Provide a private Pango font map for embedded GSK and SVG fonts.
 *
 * AUTHOR AND ORGANISATION:
 * Sammy Hegab
 * Umicom Foundation
 *
 * LICENCE:
 * LGPL-2.1-or-later
 *---------------------------------------------------------------------------*/

#pragma once

#include <pango/pangocairo.h>
#ifdef HAVE_PANGOFT
#include <pango/pangofc-fontmap.h>
#endif

/* A build can support both Win32 and Fontconfig. Only the FreeType map
 * accepts a private FcConfig. Keep the desktop's default map untouched.
 * The caller owns the result and handles an unavailable isolated map. */
static inline PangoFontMap *
gdk_embedded_font_map_new (void)
{
#ifdef HAVE_PANGOFT
  PangoFontMap *map;
  FcConfig *config;

  map = pango_cairo_font_map_new_for_font_type (CAIRO_FONT_TYPE_FT);
  if (map == NULL || !PANGO_IS_FC_FONT_MAP (map))
    {
      g_clear_object (&map);
      return NULL;
    }

  /* Start without system fonts, then let each document add its own files.
   * A NULL configuration would silently restore the system configuration. */
  config = FcConfigCreate ();
  if (config == NULL)
    {
      g_object_unref (map);
      return NULL;
    }
  pango_fc_font_map_set_config (PANGO_FC_FONT_MAP (map), config);
  FcConfigDestroy (config);
  return map;
#else
  /* Keep the platform font loader on builds that have no Fontconfig API. */
  return pango_cairo_font_map_new ();
#endif
}
