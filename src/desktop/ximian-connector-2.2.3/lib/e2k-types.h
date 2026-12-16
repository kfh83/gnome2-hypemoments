/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* Copyright (C) 2001-2004 Novell, Inc. */

#ifndef __E2K_TYPES_H__
#define __E2K_TYPES_H__

#include <glib/gi18n.h>
#include <glib.h>

typedef struct _E2kAction                     E2kAction;
typedef struct _E2kAddrEntry                  E2kAddrEntry;
typedef struct _E2kAddrList                   E2kAddrList;

typedef struct _E2kContext                    E2kContext;
typedef struct _E2kContextPrivate             E2kContextPrivate;
typedef struct _E2kContextClass               E2kContextClass;

typedef struct _E2kGlobalCatalog              E2kGlobalCatalog;
typedef struct _E2kGlobalCatalogPrivate       E2kGlobalCatalogPrivate;
typedef struct _E2kGlobalCatalogClass         E2kGlobalCatalogClass;

typedef struct _E2kOperation                  E2kOperation;

typedef struct _E2kRestriction                E2kRestriction;

typedef struct _E2kSecurityDescriptor         E2kSecurityDescriptor;
typedef struct _E2kSecurityDescriptorPrivate  E2kSecurityDescriptorPrivate;
typedef struct _E2kSecurityDescriptorClass    E2kSecurityDescriptorClass;

typedef struct _E2kSid                        E2kSid;
typedef struct _E2kSidPrivate                 E2kSidPrivate;
typedef struct _E2kSidClass                   E2kSidClass;

static inline void
_e2k_make_type_noop1 (gpointer a)
{
	(void) a;
}

static inline void
_e2k_make_type_noop2 (gpointer a, gpointer b)
{
	(void) a;
	(void) b;
}

#define _E2K_MAKE_TYPE_IS_NULL(fn) \
	(__builtin_types_compatible_p (__typeof__ (fn), void *) || \
	 __builtin_types_compatible_p (__typeof__ (fn), int))

#define _E2K_MAKE_TYPE_CALL_CLASS(fn, a, b) \
	__builtin_choose_expr ( \
		_E2K_MAKE_TYPE_IS_NULL (fn), \
		_e2k_make_type_noop2 ((a), (b)), \
		__builtin_choose_expr ( \
			__builtin_types_compatible_p (__typeof__ (fn), void (gpointer, gpointer)), \
			__builtin_choose_expr ( \
				__builtin_types_compatible_p (__typeof__ (fn), void (gpointer, gpointer)), \
				(fn), _e2k_make_type_noop2) ((a), (b)), \
			__builtin_choose_expr ( \
				_E2K_MAKE_TYPE_IS_NULL (fn) || \
				__builtin_types_compatible_p (__typeof__ (fn), void (gpointer, gpointer)), \
				_e2k_make_type_noop1, (fn)) ((a))))

#define _E2K_MAKE_TYPE_CALL_INSTANCE(fn, inst, g_class) \
	__builtin_choose_expr ( \
		_E2K_MAKE_TYPE_IS_NULL (fn), \
		_e2k_make_type_noop2 ((inst), (g_class)), \
		__builtin_choose_expr ( \
			__builtin_types_compatible_p (__typeof__ (fn), void (GTypeInstance *, gpointer)), \
			__builtin_choose_expr ( \
				__builtin_types_compatible_p (__typeof__ (fn), void (GTypeInstance *, gpointer)), \
				(fn), _e2k_make_type_noop2) ((inst), (g_class)), \
			__builtin_choose_expr ( \
				_E2K_MAKE_TYPE_IS_NULL (fn) || \
				__builtin_types_compatible_p (__typeof__ (fn), void (GTypeInstance *, gpointer)), \
				_e2k_make_type_noop1, (fn)) ((gpointer) (inst))))

#define E2K_MAKE_TYPE(type_name,TypeName,class_init,init,parent) \
static void type_name##_e2k_class_init (gpointer g_class, gpointer class_data) \
{							\
	_E2K_MAKE_TYPE_CALL_CLASS (class_init, g_class, class_data); \
}							\
static void type_name##_e2k_instance_init (GTypeInstance *instance, gpointer g_class) \
{							\
	_E2K_MAKE_TYPE_CALL_INSTANCE (init, instance, g_class); \
}							\
GType type_name##_get_type(void)			\
{							\
	static gsize type_id = 0;			\
	if (g_once_init_enter (&type_id)) {		\
		static const GTypeInfo object_info = {	\
			sizeof (TypeName##Class),	\
							\
			(GBaseInitFunc) NULL,		\
			(GBaseFinalizeFunc) NULL,	\
							\
			type_name##_e2k_class_init,	\
			(GClassFinalizeFunc) NULL,	\
			NULL,	/* class_data */	\
							\
			sizeof (TypeName),		\
			0,	/* n_preallocs */	\
			type_name##_e2k_instance_init,	\
			NULL	/* value_table */	\
		};					\
		GType type = g_type_register_static (parent, #TypeName, &object_info, 0); \
		g_once_init_leave (&type_id, type);	\
	}						\
	return (GType) type_id;				\
}

#define E2K_MAKE_TYPE_WITH_IFACE(type_name,TypeName,class_init,init,parent,iface_init,iparent) \
static void type_name##_e2k_class_init (gpointer g_class, gpointer class_data) \
{							\
	_E2K_MAKE_TYPE_CALL_CLASS (class_init, g_class, class_data); \
}							\
static void type_name##_e2k_instance_init (GTypeInstance *instance, gpointer g_class) \
{							\
	_E2K_MAKE_TYPE_CALL_INSTANCE (init, instance, g_class); \
}							\
static void type_name##_e2k_iface_init (gpointer g_iface, gpointer iface_data) \
{							\
	_E2K_MAKE_TYPE_CALL_CLASS (iface_init, g_iface, iface_data); \
}							\
GType type_name##_get_type(void)			\
{							\
	static gsize type_id = 0;			\
	if (g_once_init_enter (&type_id)) {		\
		static const GTypeInfo object_info = {	\
			sizeof (TypeName##Class),	\
							\
			(GBaseInitFunc) NULL,		\
			(GBaseFinalizeFunc) NULL,	\
							\
			type_name##_e2k_class_init,	\
			(GClassFinalizeFunc) NULL,	\
			NULL,	/* class_data */	\
							\
			sizeof (TypeName),		\
			0,	/* n_preallocs */	\
			type_name##_e2k_instance_init,	\
			NULL	/* value_table */	\
		};					\
		static const GInterfaceInfo iface_info = {	\
			type_name##_e2k_iface_init,	\
			NULL,					\
			NULL					\
		};						\
		GType type = g_type_register_static (parent, #TypeName, &object_info, 0);	\
		g_type_add_interface_static (type, iparent, &iface_info);		\
		g_once_init_leave (&type_id, type);	\
	}						\
	return (GType) type_id;				\
}

/* Put "E2K_KEEP_PRECEDING_COMMENT_OUT_OF_PO_FILES;" on a line to
 * separate a _() from a comment that doesn't go with it.
 */
#define E2K_KEEP_PRECEDING_COMMENT_OUT_OF_PO_FILES

#endif
