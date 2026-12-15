#!/bin/sh

echo_mime () {
	echo "\"$i\","
}

MIMETYPES=`cat $1`

echo "/* generated with mime-types.sh, don't edit */"
echo "static const char *const mime_types[] = {"

for i in $MIMETYPES ; do
	echo_mime;
done

echo "};"

