CC=gcc
CFLAGS=-Wall -Wno-unused-variable -Wno-inline -I../include
LIBS=-lldap -llber
OBJ=jpegPhoto.o ldap_util.o getjpeg.o postjpeg.o

jpegPhoto: $(OBJ)
	$(CC) -o jpegPhoto $(OBJ) $(LIBS)

clean:
	rm -f *.o jpegPhoto
