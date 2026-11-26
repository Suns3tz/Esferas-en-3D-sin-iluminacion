CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2
LDLIBS = -lm

TARGET = raytracer
OBJECTS = RayTracer.o sphere.o polygon.o disk.o ellipse.o cylinder.o cone.o imagen_avs.o

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $@ $(LDLIBS)

RayTracer.o: RayTracer.c poligonos.h imagen_avs.h
	$(CC) $(CFLAGS) -c RayTracer.c -o $@

sphere.o: sphere.c poligonos.h
	$(CC) $(CFLAGS) -c sphere.c -o $@

polygon.o: polygon.c poligonos.h
	$(CC) $(CFLAGS) -c polygon.c -o $@

disk.o: disk.c poligonos.h
	$(CC) $(CFLAGS) -c disk.c -o $@

ellipse.o: ellipse.c poligonos.h
	$(CC) $(CFLAGS) -c ellipse.c -o $@

cylinder.o: cylinder.c poligonos.h
	$(CC) $(CFLAGS) -c cylinder.c -o $@

cone.o: cone.c poligonos.h
	$(CC) $(CFLAGS) -c cone.c -o $@

imagen_avs.o: imagen_avs.c imagen_avs.h
	$(CC) $(CFLAGS) -c imagen_avs.c -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJECTS) $(TARGET)
