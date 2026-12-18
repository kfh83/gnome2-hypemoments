#!/usr/bin/env python3
"""Configure, patch, and build Mozilla 1.7.13 out-of-tree for Gecko/GtkMozEmbed."""
import glob
import os
import pathlib
import re
import shutil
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
    s = s.replace("-I$(DIST)/public/nss", "$(shell pkg-config --cflags-only-I nss)")
    s = s.replace("-I/usr/include/nss", "$(shell pkg-config --cflags-only-I nss)")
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

    # 12. Fix x86_64 XPTCall for modern compilers (Clang tail-call-optimizes old alloca+register-asm
    # XPTC_InvokeByIndex and destroys stack arguments for any XPCOM call with >=6 params; also fix
    # T_FLOAT register bug in xptcstubs_x86_64_linux.cpp).
    p = src / "xpcom/reflect/xptcall/src/md/unix/xptcinvoke_x86_64_linux.cpp"
    s = p.read_text()
    if "XPTC_InvokeCountStack" not in s:
        p.write_text(
            '#include "xptcprivate.h"\n\n'
            'extern "C" __attribute__((used)) PRUint32\n'
            'XPTC_InvokeCountStack(PRUint32 paramCount, nsXPTCVariant *s)\n'
            '{\n'
            '    PRUint32 nr_gpr = 1;\n'
            '    PRUint32 nr_fpr = 0;\n'
            '    PRUint32 nr_stack = 0;\n'
            '    for (PRUint32 i = 0; i < paramCount; i++, s++) {\n'
            '        if (!s->IsPtrData() &&\n'
            '            (s->type == nsXPTType::T_FLOAT || s->type == nsXPTType::T_DOUBLE)) {\n'
            '            if (nr_fpr < 8)\n'
            '                nr_fpr++;\n'
            '            else\n'
            '                nr_stack++;\n'
            '        } else {\n'
            '            if (nr_gpr < 6)\n'
            '                nr_gpr++;\n'
            '            else\n'
            '                nr_stack++;\n'
            '        }\n'
            '    }\n'
            '    return (nr_stack + 1) & ~1u;\n'
            '}\n\n'
            'extern "C" __attribute__((used)) void\n'
            'XPTC_InvokeCopyToStack(PRUint64 *d, PRUint32 paramCount, nsXPTCVariant *s,\n'
            '                       PRUint64 *gpregs, double *fpregs, nsISupports *that)\n'
            '{\n'
            '    PRUint32 nr_gpr = 1;\n'
            '    PRUint32 nr_fpr = 0;\n'
            '    PRUint64 value;\n'
            '    gpregs[0] = (PRUint64)that;\n'
            '    for (PRUint32 i = 1; i < 6; i++)\n'
            '        gpregs[i] = 0;\n'
            '    for (PRUint32 i = 0; i < 8; i++)\n'
            '        fpregs[i] = 0.0;\n'
            '    for (PRUint32 i = 0; i < paramCount; i++, s++) {\n'
            '        if (s->IsPtrData())\n'
            '            value = (PRUint64)s->ptr;\n'
            '        else {\n'
            '            switch (s->type) {\n'
            '            case nsXPTType::T_FLOAT:  value = 0; break;\n'
            '            case nsXPTType::T_DOUBLE: value = 0; break;\n'
            '            case nsXPTType::T_I8:     value = s->val.i8; break;\n'
            '            case nsXPTType::T_I16:    value = s->val.i16; break;\n'
            '            case nsXPTType::T_I32:    value = s->val.i32; break;\n'
            '            case nsXPTType::T_I64:    value = s->val.i64; break;\n'
            '            case nsXPTType::T_U8:     value = s->val.u8; break;\n'
            '            case nsXPTType::T_U16:    value = s->val.u16; break;\n'
            '            case nsXPTType::T_U32:    value = s->val.u32; break;\n'
            '            case nsXPTType::T_U64:    value = s->val.u64; break;\n'
            '            case nsXPTType::T_BOOL:   value = s->val.b; break;\n'
            '            case nsXPTType::T_CHAR:   value = s->val.c; break;\n'
            '            case nsXPTType::T_WCHAR:  value = s->val.wc; break;\n'
            '            default:                  value = (PRUint64)s->val.p; break;\n'
            '            }\n'
            '        }\n'
            '        if (!s->IsPtrData() && s->type == nsXPTType::T_DOUBLE) {\n'
            '            if (nr_fpr < 8)\n'
            '                fpregs[nr_fpr++] = s->val.d;\n'
            '            else {\n'
            '                *((double *)d) = s->val.d;\n'
            '                d++;\n'
            '            }\n'
            '        } else if (!s->IsPtrData() && s->type == nsXPTType::T_FLOAT) {\n'
            '            if (nr_fpr < 8)\n'
            '                fpregs[nr_fpr++] = s->val.d;\n'
            '            else {\n'
            '                *d = 0;\n'
            '                *((float *)d) = s->val.f;\n'
            '                d++;\n'
            '            }\n'
            '        } else {\n'
            '            if (nr_gpr < 6)\n'
            '                gpregs[nr_gpr++] = value;\n'
            '            else\n'
            '                *d++ = value;\n'
            '        }\n'
            '    }\n'
            '}\n\n'
            'asm(\n'
            '    ".section \\".text\\"\\n\\t"\n'
            '    ".align 16\\n\\t"\n'
            '    ".globl XPTC_InvokeByIndex\\n\\t"\n'
            '    ".type XPTC_InvokeByIndex,@function\\n"\n'
            '    "XPTC_InvokeByIndex:\\n\\t"\n'
            '    "pushq %rbp\\n\\t"\n'
            '    "movq %rsp, %rbp\\n\\t"\n'
            '    "pushq %r12\\n\\t"\n'
            '    "pushq %r13\\n\\t"\n'
            '    "pushq %r14\\n\\t"\n'
            '    "pushq %r15\\n\\t"\n'
            '    "subq $112, %rsp\\n\\t"\n'
            '    "movq %rdi, %r12\\n\\t"\n'
            '    "movl %esi, %r13d\\n\\t"\n'
            '    "movl %edx, %r14d\\n\\t"\n'
            '    "movq %rcx, %r15\\n\\t"\n'
            '    "movl %r14d, %edi\\n\\t"\n'
            '    "movq %r15, %rsi\\n\\t"\n'
            '    "call XPTC_InvokeCountStack@PLT\\n\\t"\n'
            '    "shlq $3, %rax\\n\\t"\n'
            '    "subq %rax, %rsp\\n\\t"\n'
            '    "movq %rsp, %rdi\\n\\t"\n'
            '    "movl %r14d, %esi\\n\\t"\n'
            '    "movq %r15, %rdx\\n\\t"\n'
            '    "leaq -144(%rbp), %rcx\\n\\t"\n'
            '    "leaq -96(%rbp), %r8\\n\\t"\n'
            '    "movq %r12, %r9\\n\\t"\n'
            '    "call XPTC_InvokeCopyToStack@PLT\\n\\t"\n'
            '    "movq (%r12), %r10\\n\\t"\n'
            '    "movq (%r10,%r13,8), %r11\\n\\t"\n'
            '    "movsd -96(%rbp), %xmm0\\n\\t"\n'
            '    "movsd -88(%rbp), %xmm1\\n\\t"\n'
            '    "movsd -80(%rbp), %xmm2\\n\\t"\n'
            '    "movsd -72(%rbp), %xmm3\\n\\t"\n'
            '    "movsd -64(%rbp), %xmm4\\n\\t"\n'
            '    "movsd -56(%rbp), %xmm5\\n\\t"\n'
            '    "movsd -48(%rbp), %xmm6\\n\\t"\n'
            '    "movsd -40(%rbp), %xmm7\\n\\t"\n'
            '    "movq -144(%rbp), %rdi\\n\\t"\n'
            '    "movq -136(%rbp), %rsi\\n\\t"\n'
            '    "movq -128(%rbp), %rdx\\n\\t"\n'
            '    "movq -120(%rbp), %rcx\\n\\t"\n'
            '    "movq -112(%rbp), %r8\\n\\t"\n'
            '    "movq -104(%rbp), %r9\\n\\t"\n'
            '    "call *%r11\\n\\t"\n'
            '    "leaq -32(%rbp), %rsp\\n\\t"\n'
            '    "popq %r15\\n\\t"\n'
            '    "popq %r14\\n\\t"\n'
            '    "popq %r13\\n\\t"\n'
            '    "popq %r12\\n\\t"\n'
            '    "popq %rbp\\n\\t"\n'
            '    "ret\\n\\t"\n'
            '    ".size XPTC_InvokeByIndex,.-XPTC_InvokeByIndex\\n"\n'
            ');\n'
        )

    p = src / "xpcom/reflect/xptcall/src/md/unix/xptcstubs_x86_64_linux.cpp"
    s = p.read_text()
    old = "            if (nr_fpr < FPR_COUNT)\n                // The value in %xmm register is already prepared to\n                // be retrieved as a float. Therefore, we pass the\n                // value verbatim, as a double without conversion.\n                dp->val.d = *(double*) ap++;"
    new = "            if (nr_fpr < FPR_COUNT)\n                // The value in %xmm register is already prepared to\n                // be retrieved as a float. Therefore, we pass the\n                // value verbatim, as a double without conversion.\n                dp->val.d = fpregs[nr_fpr++];"
    if old in s:
        p.write_text(s.replace(old, new))

    # 13. Cancel and clear XUL menu open/close timers before OpenMenu() to avoid
    # NULL dereference when OpenMenu() re-entrantly clears mOpenTimer/mCloseTimer.
    p = src / "layout/xul/base/src/nsMenuFrame.cpp"
    s = p.read_text()
    old = (
        "  if (aTimer == mOpenTimer.get()) {\n"
        "    if (!mMenuOpen && mMenuParent) {\n"
        "      nsAutoString active;\n"
        "      mContent->GetAttr(kNameSpaceID_None, nsXULAtoms::menuactive, active);\n"
        "      if (active.Equals(NS_LITERAL_STRING(\"true\"))) {\n"
        "        // We're still the active menu. Make sure all submenus/timers are closed\n"
        "        // before opening this one\n"
        "        mMenuParent->KillPendingTimers();\n"
        "        OpenMenu(PR_TRUE);\n"
        "      }\n"
        "    }\n"
        "    mOpenTimer->Cancel();\n"
        "    mOpenTimer = nsnull;\n"
        "  }"
    )
    new = (
        "  if (aTimer == mOpenTimer.get()) {\n"
        "    mOpenTimer->Cancel();\n"
        "    mOpenTimer = nsnull;\n"
        "    if (!mMenuOpen && mMenuParent) {\n"
        "      nsAutoString active;\n"
        "      mContent->GetAttr(kNameSpaceID_None, nsXULAtoms::menuactive, active);\n"
        "      if (active.Equals(NS_LITERAL_STRING(\"true\"))) {\n"
        "        // We're still the active menu. Make sure all submenus/timers are closed\n"
        "        // before opening this one\n"
        "        mMenuParent->KillPendingTimers();\n"
        "        OpenMenu(PR_TRUE);\n"
        "      }\n"
        "    }\n"
        "  }"
    )
    if old in s:
        p.write_text(s.replace(old, new))

    p = src / "layout/xul/base/src/nsMenuPopupFrame.cpp"
    s = p.read_text()
    old = (
        "  if (mCloseTimer && mTimerMenu) {\n"
        "    PRBool menuOpen = PR_FALSE;\n"
        "    mTimerMenu->MenuIsOpen(menuOpen);\n"
        "    if (menuOpen) {\n"
        "      mTimerMenu->OpenMenu(PR_FALSE);\n"
        "    }\n"
        "    mCloseTimer->Cancel();\n"
        "    mCloseTimer = nsnull;\n"
        "    mTimerMenu = nsnull;\n"
        "  }"
    )
    new = (
        "  if (mCloseTimer && mTimerMenu) {\n"
        "    nsCOMPtr<nsITimer> closeTimer(mCloseTimer);\n"
        "    nsIMenuFrame* timerMenu = mTimerMenu;\n"
        "    mCloseTimer = nsnull;\n"
        "    mTimerMenu = nsnull;\n"
        "    closeTimer->Cancel();\n"
        "    PRBool menuOpen = PR_FALSE;\n"
        "    timerMenu->MenuIsOpen(menuOpen);\n"
        "    if (menuOpen) {\n"
        "      timerMenu->OpenMenu(PR_FALSE);\n"
        "    }\n"
        "  }"
    )
    if old in s:
        p.write_text(s.replace(old, new))

    for pc in ["build/unix/mozilla-xpcom.pc.in", "build/unix/mozilla-js.pc.in"]:
        p = src / pc
        s = p.read_text()
        if "Requires: mozilla-nspr = %MOZILLA_VERSION%" in s:
            p.write_text(s.replace("Requires: mozilla-nspr = %MOZILLA_VERSION%", "Requires: nspr"))

    # Clang 20+ treats passing decayed va_list array as va_list * as an error.
    p = src / "js/src/jsapi.c"
    s = p.read_text()
    old = "#define JS_ADDRESSOF_VA_LIST(ap) (ap)"
    new = "#define JS_ADDRESSOF_VA_LIST(ap) ((va_list *)(ap))"
    if old in s:
        p.write_text(s.replace(old, new))

    # NSS 3.112+ (Fedora 45, etc.) removed crmf.h / cmmf.h / libcrmf.a.
    p = src / "security/manager/ssl/src/nsCrypto.cpp"
    s = p.read_text()
    if "HAVE_NSS_CRMF" not in s:
        s = s.replace(
            'extern "C" {\n#include "crmf.h"\n#include "pk11pqg.h"\n}\n#include "cmmf.h"',
            '#if !defined(__has_include) || __has_include("crmf.h")\n'
            '#define HAVE_NSS_CRMF 1\n'
            '#else\n'
            '#define HAVE_NSS_CRMF 0\n'
            '#endif\n'
            'extern "C" {\n'
            '#if HAVE_NSS_CRMF\n'
            '#include "crmf.h"\n'
            '#endif\n'
            '#include "pk11pqg.h"\n'
            '}\n'
            '#if HAVE_NSS_CRMF\n'
            '#include "cmmf.h"\n'
            '#endif',
        )
        s = s.replace(
            "//Utility funciton used to free the genertaed cert request messages\n"
            "static void\n"
            "nsFreeCertReqMessages(",
            "#if HAVE_NSS_CRMF\n"
            "//Utility funciton used to free the genertaed cert request messages\n"
            "static void\n"
            "nsFreeCertReqMessages(",
        )
        s = s.replace(
            "NS_IMETHODIMP\nnsCrypto::GenerateCRMFRequest(nsIDOMCRMFObject** aReturn)\n{\n",
            "#endif /* HAVE_NSS_CRMF */\n\n"
            "NS_IMETHODIMP\nnsCrypto::GenerateCRMFRequest(nsIDOMCRMFObject** aReturn)\n{\n"
            "#if !HAVE_NSS_CRMF\n"
            "  *aReturn = nsnull;\n"
            "  return NS_ERROR_NOT_IMPLEMENTED;\n"
            "#else\n",
        )
        s = s.replace(
            "  uiQueue->PostEvent(runnable);\n  return NS_OK;\n}\n\n//A wrapper for PLEvent",
            "  uiQueue->PostEvent(runnable);\n  return NS_OK;\n#endif\n}\n\n//A wrapper for PLEvent",
        )
        s = s.replace(
            "NS_IMETHODIMP\nnsCrypto::ImportUserCertificates(const nsAString& aNickname, \n"
            "                                 const nsAString& aCmmfResponse, \n"
            "                                 PRBool aDoForcedBackup, \n"
            "                                 nsAString& aReturn)\n{\n",
            "NS_IMETHODIMP\nnsCrypto::ImportUserCertificates(const nsAString& aNickname, \n"
            "                                 const nsAString& aCmmfResponse, \n"
            "                                 PRBool aDoForcedBackup, \n"
            "                                 nsAString& aReturn)\n{\n"
            "#if !HAVE_NSS_CRMF\n"
            "  return NS_ERROR_NOT_IMPLEMENTED;\n"
            "#else\n",
        )
        s = s.replace(
            "  if (certRepContent) {\n    CMMF_DestroyCertRepContent(certRepContent);\n  }\n  return rv;\n}",
            "  if (certRepContent) {\n    CMMF_DestroyCertRepContent(certRepContent);\n  }\n  return rv;\n#endif\n}",
        )
        p.write_text(s)

    # Clang reports itself as GCC 4.2, and a fortified libc needs __attribute__ in its headers
    p = src / "dbm/include/cdefs.h"
    s = p.read_text()
    old = "#if !defined(__GNUC__) || __GNUC__ < 2 || __GNUC_MINOR__ < 5\n"
    new = "#if !defined(__GNUC__) || __GNUC__ < 2 || (__GNUC__ == 2 && __GNUC_MINOR__ < 5)\n"
    if old in s:
        p.write_text(s.replace(old, new))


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
    # Keep system pkg-config paths first so Mozilla does not pick up /usr/local GNOME libraries,
    # but fall back to bootstrapped prefix libraries (e.g. gtk2 on Arch) when the system lacks gtk+-2.0.
    try:
        pc_path = subprocess.check_output(
            ["pkg-config", "--variable", "pc_path", "pkg-config"],
            text=True,
        ).strip()
        sys_pc = [d for d in pc_path.split(":") if d and not d.startswith(("/usr/local", "/opt"))]
    except (OSError, subprocess.CalledProcessError):
        sys_pc = []
    if not sys_pc:
        sys_pc = [
            "/usr/lib64/pkgconfig",
            "/usr/lib/x86_64-linux-gnu/pkgconfig",
            "/usr/lib/pkgconfig",
            "/usr/share/pkgconfig",
        ]
    env["PKG_CONFIG_PATH"] = ":".join(sys_pc)
    has_sys_gtk2 = subprocess.run(
        ["pkg-config", "--exists", "gtk+-2.0"],
        env=env,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    ).returncode == 0
    if not has_sys_gtk2:
        prefix_pcs = [
            os.path.join(prefix, "lib", "pkgconfig"),
            os.path.join(prefix, "lib64", "pkgconfig"),
        ]
        extra_pcs = [d for d in prefix_pcs if os.path.isdir(d) and d not in sys_pc]
        if extra_pcs:
            env["PKG_CONFIG_PATH"] = ":".join(sys_pc + extra_pcs)
            prefix_lib = os.path.join(prefix, "lib")
            env["LDFLAGS"] = (env.get("LDFLAGS", "") + f" -L{prefix_lib} -Wl,-rpath,{prefix_lib}").strip()
            existing_ld = env.get("LD_LIBRARY_PATH", "")
            env["LD_LIBRARY_PATH"] = f"{prefix_lib}:{existing_ld}" if existing_ld else prefix_lib
    env["CC"] = "clang -std=gnu89"
    env["CXX"] = "clang++ -std=gnu++98"
    env["CFLAGS"] = (
        "-O2 -fno-delete-null-pointer-checks -fno-strict-aliasing "
        "-Wno-implicit-function-declaration -Wno-implicit-int -Wno-int-conversion "
        "-Wno-incompatible-function-pointer-types -Wno-incompatible-pointer-types"
    )
    env["CXXFLAGS"] = (
        "-O2 -fno-delete-null-pointer-checks -fno-strict-aliasing "
        "-Wno-narrowing -Wno-c++11-narrowing -fpermissive "
        "-fno-builtin-wcslen -fno-builtin-wmemchr -fno-builtin-wmemcmp "
        "-fno-builtin-wmemset -fno-builtin-wcscmp -fno-builtin-wcschr"
    )
    if glob.glob("/lib/ld-musl-*.so.1"):
        ldflags = env.get("LDFLAGS", "")
        env["LDFLAGS"] = (ldflags + " -Wl,-z,stack-size=2097152").strip()
    env["ac_cv_cxx_exceptions_flags"] = "-fno-exceptions"
    # Ensure ASan/LSan env vars from sanitizer build runs don't affect build tools like xpidl.
    env.pop("ASAN_OPTIONS", None)
    env.pop("UBSAN_OPTIONS", None)

    log_file = obj_dir / "build.log"

    def run_logged(cmd: list[str], cwd: pathlib.Path, run_env: dict[str, str], check: bool = True) -> int:
        with log_file.open("a", encoding="utf-8", errors="replace") as log_fp:
            log_fp.write(f"\n=== Running: {' '.join(cmd)} ===\n")
            log_fp.flush()
            proc = subprocess.run(cmd, cwd=cwd, env=run_env, stdout=log_fp, stderr=subprocess.STDOUT)
        if check and proc.returncode != 0:
            lines = log_file.read_text(encoding="utf-8", errors="replace").splitlines()
            tail = "\n".join(lines[-80:])
            sys.stderr.write(f"Mozilla build step failed (full log: {log_file}):\n{tail}\n")
            raise subprocess.CalledProcessError(proc.returncode, cmd)
        return proc.returncode

    log_file.write_text("", encoding="utf-8")

    if not (obj_dir / "config/autoconf.mk").exists():
        run_logged(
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
            run_env=env,
        )

    make_cmd = shutil.which("gmake") or "make"
    run_logged([make_cmd, "-j4"], cwd=obj_dir, run_env=env)

    dist_bin = obj_dir / "dist/bin"
    reg_env = env.copy()
    reg_env["LD_LIBRARY_PATH"] = str(dist_bin)
    reg_env["MOZILLA_FIVE_HOME"] = str(dist_bin)
    reg_env.pop("DISPLAY", None)
    rc = run_logged([str(dist_bin / "regxpcom")], cwd=dist_bin, run_env=reg_env, check=False)
    compreg = dist_bin / "components/compreg.dat"
    if rc != 0 and (not compreg.exists() or compreg.stat().st_size < 10000):
        lines = log_file.read_text(encoding="utf-8", errors="replace").splitlines()
        tail = "\n".join(lines[-80:])
        sys.stderr.write(f"regxpcom failed (full log: {log_file}):\n{tail}\n")
        raise subprocess.CalledProcessError(rc, [str(dist_bin / "regxpcom")])

    stamp_file.write_text("/* Generated after mozilla-1.7.13 build completes. */\n#define HAVE_MOZILLA_1_7_13 1\n")


if __name__ == "__main__":
    main()
