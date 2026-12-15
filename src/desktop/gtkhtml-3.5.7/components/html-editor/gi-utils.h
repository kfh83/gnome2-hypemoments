#ifndef TMP_GI_UTILS
#define TMP_GI_UTILS

#define TMP_GI_MAKE_TYPE(l,str,t,ci,i,parent) \
GType l##_get_type(void)\
{\
	static gsize type = 0;				\
	if (g_once_init_enter (&type)) {		\
		static GTypeInfo const object_info = {	\
			sizeof (t##Class),		\
							\
			NULL,				\
			NULL,				\
							\
			ci,				\
			NULL,				\
			NULL,	/* class_data */	\
							\
			sizeof (t),			\
			0,	/* n_preallocs */	\
			i,				\
			NULL,	/* value_table */	\
		};					\
		GType gtype = g_type_register_static (parent, str, &object_info, 0); \
		g_once_init_leave (&type, gtype);	\
	}						\
	return type;					\
}

#endif
