bin_PROGRAMS = genant

genant_SOURCES = ../../../common/src/genant/genant.cpp

genant_LDADD = \
	$(MLE_ROOT)/lib/libDPPGen.so \
	$(MLE_ROOT)/lib/libDPP.so \
	$(MLE_ROOT)/lib/libDWP.so \
	$(MLE_ROOT)/lib/libplayprint.so \
	$(MLE_ROOT)/lib/libmlutil.so \
	$(MLE_ROOT)/lib/libmlmath.so \
	-ldl

genant_CPPFLAGS = \
	-DMLE_NOT_UTIL_DLL \
	-DMLE_NOT_MATH_DLL \
	-DMLE_NOT_DWP_DLL \
	-I$(top_srcdir)/../../common/include \
	-I$(top_srcdir)/../../../runtime/common/include \
	-I$(MLE_ROOT)/include \
	-std=c++17

genant_LDFLAGS = \
	-Wl,-rpath=$(MLE_ROOT)/lib \
	-Wl,--no-as-needed

if HAVE_LOG4CXX
#genant_SOURCES += \
#    source.h \
#    source.cpp
	
genant_CPPFLAGS += $(LOG4CXX_CFLAGS)
#genant_CPPFLAGS += -DLINUX -D_REENTRANT -D_GNU_SOURCE -I/usr/local/include -I/usr/include/apr-1.0

genant_LDFLAGS += -Wl,-rpath=/usr/local/lib
genant_LDADD += $(LOG4CXX_LIBS)
#genant_LDADD += -L/usr/local/lib -llog4cxx
endif
