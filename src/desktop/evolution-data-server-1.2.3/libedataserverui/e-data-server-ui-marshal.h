
#ifndef __e_data_server_ui_marshal_MARSHAL_H__
#define __e_data_server_ui_marshal_MARSHAL_H__

#include	<glib-object.h>

G_BEGIN_DECLS

/* NONE:NONE (./e-data-server-ui-marshal.list:1) */
#define e_data_server_ui_marshal_VOID__VOID	g_cclosure_marshal_VOID__VOID
#define e_data_server_ui_marshal_NONE__NONE	e_data_server_ui_marshal_VOID__VOID

/* NONE:POINTER (./e-data-server-ui-marshal.list:2) */
#define e_data_server_ui_marshal_VOID__POINTER	g_cclosure_marshal_VOID__POINTER
#define e_data_server_ui_marshal_NONE__POINTER	e_data_server_ui_marshal_VOID__POINTER

/* BOOLEAN:OBJECT,BOXED (./e-data-server-ui-marshal.list:3) */
extern void e_data_server_ui_marshal_BOOLEAN__OBJECT_BOXED (GClosure     *closure,
                                                            GValue       *return_value,
                                                            guint         n_param_values,
                                                            const GValue *param_values,
                                                            gpointer      invocation_hint,
                                                            gpointer      marshal_data);

G_END_DECLS

#endif /* __e_data_server_ui_marshal_MARSHAL_H__ */

