/*-----------------------------------------------------------------------------
 * Umicom GTK
 * File: testsuite/tools/validate-command.c
 *
 * PURPOSE:
 *   Check the exit code and UTF-8 diagnostics of GtkBuilder validation without a shell.
 *
 * AUTHOR AND ORGANISATION:
 * Sammy Hegab
 * Umicom Foundation (Windows integration)
 *
 * LICENCE:
 * LGPL-2.1-or-later
 *
 *---------------------------------------------------------------------------*/

#include <gio/gio.h>
#include <gtk/gtk.h>
#include <string.h>

/* Only normalize the platform newline. In particular, smart quotes in GTK
 * diagnostics must survive unchanged, as must unexpected extra lines. */
static char *
normalize_lines (const char *text)
{
  char **parts = g_strsplit (text, "\r\n", -1);
  char *result = g_strjoinv ("\n", parts);
  g_strfreev (parts);
  return result;
}

static char *
reference_text (const char *name,
                const char *suffix)
{
  char *path = g_strconcat (name, suffix, NULL);
  char *data = NULL;
  GError *error = NULL;
  gsize size;
  if (!g_file_get_contents (path, &data, &size, &error))
    {
      g_printerr ("%s\n", error->message);
      g_error_free (error);
      g_free (path);
      return NULL;
    }
  g_free (path);
  if (memchr (data, '\0', size) || !g_utf8_validate (data, size, NULL))
    {
      g_printerr ("Invalid UTF-8 in %s%s\n", name, suffix);
      g_free (data);
      return NULL;
    }
  char *text = normalize_lines (data);
  g_free (data);
  return text;
}

/* Preserve the message, required version and filename. GLib releases can
 * place the cursor at different positions within the same start tag. Require
 * a real numeric line and column before comparing the message. */
static const char *
diagnostic_body (const char *text,
                 const char *file)
{
  if (!g_str_has_prefix (text, file))
    return text;
  const char *at = text + strlen (file);
  for (int field = 0; field < 2; field++)
    {
      if (*at != ':' || !g_ascii_isdigit (at[1]))
        return text;
      do at++; while (g_ascii_isdigit (*at));
    }
  return *at == ' ' ? at + 1 : text;
}

static gint
compare_entries (gconstpointer a, gconstpointer b, gpointer data)
{
  (void) data;
  return strcmp (*(const char * const *) a, *(const char * const *) b);
}

/* GtkBuilder returns a set of objects, not an ordered sequence. Compare
 * complete lines within each section, keeping repeated names and types.
 * Reordering must never move a callback into the objects section. */
static gboolean
same_entries (const char *a, const char *b)
{
  g_auto(GStrv) left = g_strsplit (a, "\n", -1);
  g_auto(GStrv) right = g_strsplit (b, "\n", -1);

  if (g_strv_length (left) != g_strv_length (right))
    return FALSE;
  g_sort_array (left, g_strv_length (left), sizeof (char *), compare_entries, NULL);
  g_sort_array (right, g_strv_length (right), sizeof (char *), compare_entries, NULL);
  return g_strv_equal ((const char * const *) left, (const char * const *) right);
}

static gboolean
same_listing (const char *actual, const char *expected)
{
  const char *heading = "Objects:\n";
  if (!g_str_has_prefix (actual, heading) || !g_str_has_prefix (expected, heading) ||
      !g_str_has_suffix (actual, "\n") || !g_str_has_suffix (expected, "\n"))
    return FALSE;

  g_auto(GStrv) a = g_strsplit (actual + strlen (heading), "\n\nCallbacks:\n", -1);
  g_auto(GStrv) b = g_strsplit (expected + strlen (heading), "\n\nCallbacks:\n", -1);
  guint count = g_strv_length (a);
  if (count != g_strv_length (b) || count < 1 || count > 2)
    return FALSE;
  for (guint i = 0; i < count; i++)
    if (!same_entries (a[i], b[i]))
      return FALSE;
  return TRUE;
}

/* The saved settings list predates several interface properties and uses
 * Unix print backends. Keep its property names as a compatibility floor.
 * Check the complete, ordered output, values and deprecation marks against
 * an independent GTK object in the same isolated display environment. */
static char *
settings_reference (const char *baseline)
{
  if (!gtk_init_check ())
    {
      g_printerr ("Cannot open the GTK settings display\n");
      return NULL;
    }
  GtkSettings *settings = gtk_settings_get_default ();
  if (settings == NULL)
    return NULL;
  GObjectClass *klass = G_OBJECT_GET_CLASS (settings);
  g_auto(GStrv) lines = g_strsplit (baseline, "\n", -1);
  for (guint i = 0; lines[i]; i++)
    {
      char *name = g_strstrip (lines[i]);
      if (*name == '\0')
        continue;
      if (*name == '!')
        name = g_strchug (name + 1);
      char *end = strchr (name, ':');
      if (!end)
        return NULL;
      *end = '\0';
      if (!g_object_class_find_property (klass, name))
        {
          g_printerr ("Missing setting %s\n", name);
          return NULL;
        }
    }

  guint count;
  g_autofree GParamSpec **props = g_object_class_list_properties (klass, &count);
  int width = 0;
  for (guint i = 0; i < count; i++)
    width = MAX (width, (int) strlen (props[i]->name));
  g_autoptr(GString) result = g_string_new (NULL);
  for (guint i = 0; i < count; i++)
    {
      GParamSpec *prop = props[i];
      GValue value = G_VALUE_INIT;
      g_value_init (&value, G_PARAM_SPEC_VALUE_TYPE (prop));
      g_object_get_property (G_OBJECT (settings), prop->name, &value);
      g_autofree char *text = NULL;
      if (G_VALUE_HOLDS_ENUM (&value))
        {
          GEnumValue *entry = g_enum_get_value (G_PARAM_SPEC_ENUM (prop)->enum_class,
                                                g_value_get_enum (&value));
          if (entry)
            text = g_strdup (entry->value_name);
        }
      else
        text = g_strdup_value_contents (&value);
      g_value_unset (&value);
      if (text == NULL)
        return NULL;
      gboolean deprecated = (prop->flags & G_PARAM_DEPRECATED) != 0;
      g_string_append_printf (result, "%s%*s: %s\n", deprecated ? "!" : "",
                              width + 2 - deprecated, prop->name, text);
    }
  return g_string_free (g_steal_pointer (&result), FALSE);
}

int
main (int argc, char **argv)
{
/* The original argument list remains valid for validation. A final mode selects the other tool checks. Retain the earlier implementation for review. */
#if 0
  if (argc != 4)
    return 2;
#endif
  if (argc != 4 && argc != 5)
    return 2;
  const char *mode = argc == 5 ? argv[4] : "validate";
  gboolean validation = g_str_equal (mode, "validate");
  gboolean enumerate = g_str_equal (mode, "enumerate");
  const char *name = argv[2];
  g_autofree char *file = g_strconcat (name, ".ui", NULL);
  /* Keep the old XML snapshots for comparison. These three GTK 3
   * migrations now resolve a page boolean or use the GTK 4 dialog box.
   * Require the updated exact XML, with no fallback to stale output. */
  gboolean migration = g_str_equal (mode, "simplify-3to4");
  gboolean new_xml = migration && (g_str_equal (name, "dialog") ||
                                    g_str_equal (name, "gtkfilechooserdialog") ||
                                    g_str_equal (name, "nm-crash"));
#if 0
  g_autofree char *expected = reference_text (name, ".expected");
#else
  g_autofree char *expected = reference_text (name, new_xml ? ".gtk4.expected" : ".expected");
#endif
  /* The accessibility warning is recoverable. The other invalid files
   * must cause validation to fail, even if their diagnostic text matches. */
/* Only validation has deliberately invalid fixtures and expected warning files. Retain the earlier implementation for review. */
#if 0
  gboolean invalid = g_str_has_prefix (name, "invalid");
  int expected_status = invalid && !g_str_equal (name, "invalid4") ? 1 : 0;
  g_autofree char *errors = invalid || g_str_equal (name, "valid5")
                         ? reference_text (name, ".errors") : g_strdup ("");
#endif
  gboolean invalid = validation && g_str_has_prefix (name, "invalid");
  int expected_status = invalid && !g_str_equal (name, "invalid4") ? 1 : 0;
  /* A GTK 3 conversion must flag properties without a direct GTK 4
   * equivalent. Keep the validation-only rule for review. Require these
   * two fixtures to report every unmapped name and position verbatim,
   * while every other successful conversion still requires empty stderr. */
#if 0
  g_autofree char *errors = validation && (invalid || g_str_equal (name, "valid5"))
                         ? reference_text (name, ".errors") : g_strdup ("");
#else
  gboolean needs_review = migration && (g_str_equal (name, "gtkfilechooserdialog") ||
                                         g_str_equal (name, "office-runner"));
  g_autofree char *errors = ((validation && (invalid || g_str_equal (name, "valid5"))) ||
                             needs_review)
                           ? reference_text (name, ".errors") : g_strdup ("");
#endif
  if (!expected || !errors)
    return 1;

  /* The original reference carries the build version of its author. Only
   * that field changes when testing a different GTK minor release. */
  if (g_str_equal (name, "invalid5") &&
      g_str_has_suffix (errors, "current version is 4.19\n"))
    {
      errors[strlen (errors) - strlen ("4.19\n")] = '\0';
      char *updated = g_strconcat (errors, argv[3], "\n", NULL);
      g_free (errors);
      errors = updated;
    }

  /* Pass individual arguments so a space in the build path is harmless.
   * A broken pipe, invalid UTF-8 or abnormal child exit must fail Meson. */
  g_autoptr(GError) error = NULL;
/* A fixed validate invocation cannot exercise the remaining tools. Supply explicit arguments per operation. Retain the earlier implementation for review. */
#if 0
  g_autoptr(GSubprocess) child = g_subprocess_new (G_SUBPROCESS_FLAGS_STDOUT_PIPE |
                                                 G_SUBPROCESS_FLAGS_STDERR_PIPE,
                                                 &error, argv[1], "validate",
                                                 "--deprecations", file, NULL);
#endif
  /* Build a literal argument vector. No shell parsing or PATH lookup
   * is needed for the executable that Meson supplies as a dependency. */
  const char *args[5] = { argv[1], NULL };
  if (validation)
    {
      args[1] = "validate";
      args[2] = "--deprecations";
      args[3] = file;
    }
  else if (g_str_equal (mode, "simplify"))
    {
      args[1] = "simplify";
      args[2] = file;
    }
  else if (g_str_equal (mode, "simplify-3to4") || enumerate)
    {
      args[1] = enumerate ? "enumerate" : "simplify";
      args[2] = enumerate ? "--callbacks" : "--3to4";
      args[3] = file;
    }
  else if (g_str_equal (mode, "settings"))
    {
      char *current = settings_reference (expected);
      if (!current)
        return 1;
      g_free (expected);
      expected = current;
    }
  else
    return 2;

  g_autoptr(GSubprocess) child = g_subprocess_newv (args, G_SUBPROCESS_FLAGS_STDOUT_PIPE |
                                                       G_SUBPROCESS_FLAGS_STDERR_PIPE,
                                                  &error);
  g_autofree char *out = NULL;
  g_autofree char *err = NULL;
  if (!child || !g_subprocess_communicate_utf8 (child, NULL, NULL, &out, &err, &error))
    {
      g_printerr ("%s\n", error->message);
      return 1;
    }
  g_autofree char *output = normalize_lines (out);
  g_autofree char *diagnostics = normalize_lines (err);
  int status = g_subprocess_get_if_exited (child) ? g_subprocess_get_exit_status (child) : -1;
/* Only enumeration is unordered and only validation accepts source-coordinate variations. Retain the earlier implementation for review. */
#if 0
  if (status != expected_status || !g_str_equal (output, expected) ||
      !g_str_equal (diagnostic_body (diagnostics, file), diagnostic_body (errors, file)) ||
      g_str_has_prefix (diagnostics, file) != g_str_has_prefix (errors, file))
#endif
  gboolean output_matches = enumerate ? same_listing (output, expected) : g_str_equal (output, expected);
  gboolean diagnostics_match = validation
      ? (g_str_equal (diagnostic_body (diagnostics, file), diagnostic_body (errors, file)) &&
         g_str_has_prefix (diagnostics, file) == g_str_has_prefix (errors, file))
      : g_str_equal (diagnostics, errors);
  if (status != expected_status || !output_matches || !diagnostics_match)
    {
      g_printerr ("%s expected exit %d, got %d\nExpected stdout:\n%sActual stdout:\n%s"
                  "Expected stderr:\n%sActual stderr:\n%s",
                  file, expected_status, status, expected, output, errors, diagnostics);
      return 1;
    }
  return 0;
}
