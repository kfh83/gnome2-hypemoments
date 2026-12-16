#!/usr/bin/env python3
"""Configure, patch, and build Mozilla 1.7.13 out-of-tree for Gecko/GtkMozEmbed."""
import os
import pathlib
import re
import subprocess
import sys


def patch_tree(src: pathlib.Path) -> None:
    """Apply minimal idempotent patches for Clang, x86_64, Perl 5.38+, Pango, and system NSS 3."""
    # 1. Perl 5.22+ removed defined(@array)
    p = src / "config/milestone.pl"
    s = p.read_text()
    if "defined(@TEMPLATE_FILE)" in s:
        p.write_text(s.replace("defined(@TEMPLATE_FILE)", "@TEMPLATE_FILE"))

    # 2. C++ two-phase template lookup in xpcom/ds hashtables
    for fn in [
        "nsBaseHashtable.h",
        "nsInterfaceHashtable.h",
        "nsDataHashtable.h",
        "nsClassHashtable.h",
        "nsRefPtrHashtable.h",
    ]:
        p = src / "xpcom/ds" / fn
        if not p.exists():
            continue
        s = p.read_text()
        orig = s
        for meth in [
            "GetEntry", "PutEntry", "RemoveEntry", "RawRemoveEntry",
            "EnumerateEntries", "Clear", "Count", "IsInitialized", "Init",
        ]:
            s = re.sub(rf"(?<![A-Za-z0-9_>.:])({meth}\s*\()", r"this->\1", s)
        s = re.sub(r"(PRBool|PRUint32|void|EntryType\*)\s+this->", r"\1 ", s)
        if s != orig:
            p.write_text(s)

    # 3. 64-bit pointer-to-uint32 cast in nsHttpConnectionMgr.cpp
    p = src / "netwerk/protocol/http/src/nsHttpConnectionMgr.cpp"
    s = p.read_text()
    old = "    PRUint16 name  = (PRUint32(param) & 0xFFFF0000) >> 16;\n    PRUint16 value =  PRUint32(param) & 0x0000FFFF;"
    new = "    PRUint16 name  = (PRUint16)(((PRUptrdiff)(param) & 0xFFFF0000) >> 16);\n    PRUint16 value = (PRUint16)((PRUptrdiff)(param) & 0x0000FFFF);"
    if old in s:
        p.write_text(s.replace(old, new))

    # 4. Drop removed pango/pangox.h in nsDeviceContextGTK.cpp (Xft handles fonts)
    p = src / "gfx/src/gtk/nsDeviceContextGTK.cpp"
    s = p.read_text()
    if "#include <pango/pangox.h>" in s:
        s = s.replace("#include <pango/pangox.h>\n", "")
        idx = s.index("#if defined(MOZ_WIDGET_GTK2) && defined(MOZ_ENABLE_COREXFONTS)")
        s = s[:idx] + (
            "#if defined(MOZ_WIDGET_GTK2) && defined(MOZ_ENABLE_COREXFONTS)\n"
            "static void\n"
            "xlfd_from_pango_font_description(GtkWidget *aWidget,\n"
            "                                 const PangoFontDescription *aFontDesc,\n"
            "                                 nsString& aFontName)\n"
            "{\n"
            "  if (!aFontDesc)\n"
            "    return;\n"
            "  const char *family = pango_font_description_get_family(aFontDesc);\n"
            "  if (family)\n"
            "    aFontName.AppendWithConversion(family);\n"
            "}\n"
            "#endif /* MOZ_WIDGET_GTK2 && MOZ_ENABLE_COREXFONTS */\n"
        )
        p.write_text(s)

    # 5. Missing $(LIBS_DIR) for system-NSPR GTK2 link in gfx/src/gtk/Makefile.in
    p = src / "gfx/src/gtk/Makefile.in"
    s = p.read_text()
    old = "ifdef MOZ_ENABLE_GTK2\nEXTRA_DSO_LDOPTS += $(MOZ_COMPONENT_LIBS) \\"
    new = "ifdef MOZ_ENABLE_GTK2\nEXTRA_DSO_LDOPTS += $(LIBS_DIR) \\\n\t\t$(MOZ_COMPONENT_LIBS) \\"
    if old in s:
        p.write_text(s.replace(old, new))

    # 6. 64-bit GdkAtom <-> guint casts in widget/src/gtk2/nsDragService.cpp
    p = src / "widget/src/gtk2/nsDragService.cpp"
    s = p.read_text()
    orig = s
    s = s.replace("listTarget->info = (guint)listAtom;", "listTarget->info = GPOINTER_TO_UINT(listAtom);")
    s = s.replace("target->info = (guint)atom;", "target->info = GPOINTER_TO_UINT(atom);")
    s = s.replace("plainTarget->info = (guint)plainAtom;", "plainTarget->info = GPOINTER_TO_UINT(plainAtom);")
    s = s.replace("urlTarget->info = (guint)urlAtom;", "urlTarget->info = GPOINTER_TO_UINT(urlAtom);")
    s = s.replace("GdkAtom atom = (GdkAtom)aInfo;", "GdkAtom atom = (GdkAtom)GUINT_TO_POINTER(aInfo);")
    if s != orig:
        p.write_text(s)

    # 7. Friend default argument in layout/xul/base/src/nsStackFrame.h
    p = src / "layout/xul/base/src/nsStackFrame.h"
    s = p.read_text()
    old = (
        "class nsStackFrame : public nsBoxFrame\n"
        "{\n"
        "public:\n"
        "\n"
        "  friend nsresult NS_NewStackFrame(nsIPresShell* aPresShell, nsIFrame** aNewFrame, nsIBoxLayout* aLayout = nsnull);"
    )
    new = (
        "nsresult NS_NewStackFrame(nsIPresShell* aPresShell, nsIFrame** aNewFrame, nsIBoxLayout* aLayout = nsnull);\n"
        "\n"
        "class nsStackFrame : public nsBoxFrame\n"
        "{\n"
        "public:\n"
        "\n"
        "  friend nsresult NS_NewStackFrame(nsIPresShell* aPresShell, nsIFrame** aNewFrame, nsIBoxLayout* aLayout);"
    )
    if old in s:
        p.write_text(s.replace(old, new))

    # 8. Build PSM (security/manager) against system NSS 3 instead of bundled 2006 NSS
    p = src / "security/manager/Makefile.in"
    s = p.read_text()
    if ".nss.cleaned" in s:
        idx = s.index("include $(topsrcdir)/config/rules.mk")
        s = s[:idx] + (
            "include $(topsrcdir)/config/rules.mk\n\n"
            "dependclean export packages chrome libs install::\n"
            "\t$(MAKE) -C boot $@\n"
            "\t$(MAKE) -C ssl $@\n"
            "ifdef MOZ_XUL\n"
            "\t$(MAKE) -C pki $@\n"
            "endif\n"
        )
        p.write_text(s)

    p = src / "security/manager/ssl/src/Makefile.in"
    s = p.read_text()
    orig = s
    s = s.replace("-I$(DIST)/public/nss", "-I/usr/include/nss")
    s = s.replace("EXTRA_DEPS = $(NSS_DEP_LIBS)", "EXTRA_DEPS =")
    s = s.replace("$(NSS_LIBS)", "-lsmime3 -lssl3 -lnss3 -lnssutil3")
    if s != orig:
        p.write_text(s)

    p = src / "security/manager/ssl/src/nsKeygenHandler.cpp"
    s = p.read_text()
    old = (
        "DERTemplate CERTSubjectPublicKeyInfoTemplate[] = {\n"
        "    { DER_SEQUENCE,\n"
        "          0, nsnull, sizeof(CERTSubjectPublicKeyInfo) },\n"
        "    { DER_INLINE,\n"
        "          offsetof(CERTSubjectPublicKeyInfo,algorithm),\n"
        "          SECAlgorithmIDTemplate, },\n"
        "    { DER_BIT_STRING,\n"
        "          offsetof(CERTSubjectPublicKeyInfo,subjectPublicKey), },\n"
        "    { 0, }\n"
        "};\n\n"
        "DERTemplate CERTPublicKeyAndChallengeTemplate[] =\n"
        "{\n"
        "    { DER_SEQUENCE, 0, nsnull, sizeof(CERTPublicKeyAndChallenge) },\n"
        "    { DER_ANY, offsetof(CERTPublicKeyAndChallenge,spki), },\n"
        "    { DER_IA5_STRING, offsetof(CERTPublicKeyAndChallenge,challenge), },\n"
        "    { 0, }\n"
        "};\n\n"
        "DERTemplate SECAlgorithmIDTemplate[] = {\n"
        "    { DER_SEQUENCE,\n"
        "\t  0, NULL, sizeof(SECAlgorithmID) },\n"
        "    { DER_OBJECT_ID,\n"
        "\t  offsetof(SECAlgorithmID,algorithm), },\n"
        "    { DER_OPTIONAL | DER_ANY,\n"
        "\t  offsetof(SECAlgorithmID,parameters), },\n"
        "    { 0, }\n"
        "};"
    )
    new = (
        "static DERTemplate SECAlgorithmIDTemplate[] = {\n"
        "    { DER_SEQUENCE,\n"
        "\t  0, NULL, sizeof(SECAlgorithmID) },\n"
        "    { DER_OBJECT_ID,\n"
        "\t  offsetof(SECAlgorithmID,algorithm), },\n"
        "    { DER_OPTIONAL | DER_ANY,\n"
        "\t  offsetof(SECAlgorithmID,parameters), },\n"
        "    { 0, }\n"
        "};\n\n"
        "static DERTemplate CERTSubjectPublicKeyInfoTemplate[] = {\n"
        "    { DER_SEQUENCE,\n"
        "          0, nsnull, sizeof(CERTSubjectPublicKeyInfo) },\n"
        "    { DER_INLINE,\n"
        "          offsetof(CERTSubjectPublicKeyInfo,algorithm),\n"
        "          SECAlgorithmIDTemplate, },\n"
        "    { DER_BIT_STRING,\n"
        "          offsetof(CERTSubjectPublicKeyInfo,subjectPublicKey), },\n"
        "    { 0, }\n"
        "};\n\n"
        "static DERTemplate CERTPublicKeyAndChallengeTemplate[] =\n"
        "{\n"
        "    { DER_SEQUENCE, 0, nsnull, sizeof(CERTPublicKeyAndChallenge) },\n"
        "    { DER_ANY, offsetof(CERTPublicKeyAndChallenge,spki), },\n"
        "    { DER_IA5_STRING, offsetof(CERTPublicKeyAndChallenge,challenge), },\n"
        "    { 0, }\n"
        "};"
    )
    if old in s:
        p.write_text(s.replace(old, new))

    # 9. GNU Make 3.82+ backslash continuation whitespace in extensions/p3p/Makefile.in
    p = src / "extensions/p3p/Makefile.in"
    s = p.read_text()
    s2 = re.sub(r"(-DHAS_[A-Z_]+)\\", r"\1 \\", s)
    if s2 != s:
        p.write_text(s2)

    # 10. Do not install conflicting mozilla-nspr.pc or mozilla-nss.pc; depend on system nspr
    p = src / "build/unix/Makefile.in"
    s = p.read_text()
    old = (
        "pkg_config_files=$(MOZ_APP_NAME)-nspr.pc $(MOZ_APP_NAME)-xpcom.pc \\\n"
        "\t$(MOZ_APP_NAME)-js.pc $(MOZ_APP_NAME)-gtkmozembed.pc \\\n"
        "\t$(MOZ_APP_NAME)-nss.pc $(MOZ_APP_NAME)-plugin.pc"
    )
    new = (
        "pkg_config_files=$(MOZ_APP_NAME)-xpcom.pc \\\n"
        "\t$(MOZ_APP_NAME)-js.pc $(MOZ_APP_NAME)-gtkmozembed.pc \\\n"
        "\t$(MOZ_APP_NAME)-plugin.pc"
    )
    if old in s:
        p.write_text(s.replace(old, new))

    # 11. Fix out-of-bounds read in EmbedPrivate::SetProfilePath (strlen(aDir) -> strlen(aName))
    p = src / "embedding/browser/gtk/src/EmbedPrivate.cpp"
    s = p.read_text()
    old = "sProfileName = (char *)nsMemory::Clone(aName, strlen(aDir) + 1);"
    new = "sProfileName = (char *)nsMemory::Clone(aName, strlen(aName) + 1);"
    if old in s:
        p.write_text(s.replace(old, new))

    for pc in ["build/unix/mozilla-xpcom.pc.in", "build/unix/mozilla-js.pc.in"]:
        p = src / pc
        s = p.read_text()
        if "Requires: mozilla-nspr = %MOZILLA_VERSION%" in s:
            p.write_text(s.replace("Requires: mozilla-nspr = %MOZILLA_VERSION%", "Requires: nspr"))


def main() -> None:
    repo_root = pathlib.Path(sys.argv[1])
    obj_dir = pathlib.Path(sys.argv[2])
    prefix = sys.argv[3]
    libdir = sys.argv[4]
    stamp_file = pathlib.Path(sys.argv[5])

    src_dir = repo_root / "src/desktop/mozilla-1.7.13-source"
    if not (src_dir / "configure").exists():
        subprocess.check_call(
            [sys.executable, str(repo_root / "tools/fetch_sources.py"), str(repo_root / "manifests/mozilla-1.7.13.txt")]
        )

    patch_tree(src_dir)
    obj_dir.mkdir(parents=True, exist_ok=True)

    env = os.environ.copy()
    # Keep system pkg-config paths so Mozilla does not pick up /usr/local GNOME libraries.
    env["PKG_CONFIG_PATH"] = "/usr/lib/x86_64-linux-gnu/pkgconfig:/usr/share/pkgconfig"
    env["CC"] = "clang -std=gnu89"
    env["CXX"] = "clang++ -std=gnu++98"
    env["CFLAGS"] = (
        "-O2 -fno-delete-null-pointer-checks -fno-strict-aliasing "
        "-Wno-implicit-function-declaration -Wno-implicit-int -Wno-int-conversion "
        "-Wno-incompatible-function-pointer-types"
    )
    env["CXXFLAGS"] = (
        "-O2 -fno-delete-null-pointer-checks -fno-strict-aliasing "
        "-Wno-narrowing -Wno-c++11-narrowing -fpermissive"
    )
    env["ac_cv_cxx_exceptions_flags"] = "-fno-exceptions"
    # Ensure ASan/LSan env vars from sanitizer build runs don't affect build tools like xpidl.
    env.pop("ASAN_OPTIONS", None)
    env.pop("UBSAN_OPTIONS", None)

    if not (obj_dir / "config/autoconf.mk").exists():
        subprocess.check_call(
            [
                str(src_dir / "configure"),
                f"--prefix={prefix}",
                f"--libdir={libdir}",
                "--enable-default-toolkit=gtk2",
                "--enable-xft",
                "--disable-freetype2",
                "--disable-gnomevfs",
                "--with-system-zlib",
                "--with-system-jpeg",
                "--with-system-nspr",
                "--enable-crypto",
                "--disable-mailnews",
                "--disable-ldap",
                "--disable-composer",
                "--disable-calendar",
                "--disable-tests",
                "--disable-debug",
                "--disable-jsd",
                "--disable-installer",
                "--disable-updater",
                "--enable-extensions=cookie,wallet,xml-rpc,xmlextras,pref,transformiix,universalchardet,webservices,typeaheadfind,p3p",
            ],
            cwd=obj_dir,
            env=env,
        )

    subprocess.check_call(["gmake", "-j4"], cwd=obj_dir, env=env)

    dist_bin = obj_dir / "dist/bin"
    reg_env = env.copy()
    reg_env["LD_LIBRARY_PATH"] = str(dist_bin)
    reg_env["MOZILLA_FIVE_HOME"] = str(dist_bin)
    reg_env.pop("DISPLAY", None)
    res = subprocess.run([str(dist_bin / "regxpcom")], cwd=dist_bin, env=reg_env)
    compreg = dist_bin / "components/compreg.dat"
    if res.returncode != 0 and (not compreg.exists() or compreg.stat().st_size < 10000):
        raise subprocess.CalledProcessError(res.returncode, res.args)

    stamp_file.write_text("/* Generated after mozilla-1.7.13 build completes. */\n#define HAVE_MOZILLA_1_7_13 1\n")


if __name__ == "__main__":
    main()
