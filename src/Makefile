EXECS = mapagent
CFLAGS+=-I. -Iinclude -Iutils -Icore -Iipc -D_GNU_SOURCE
CFLAGS+= -g -Wall

OBJS = \
	utils/debug.o \
	utils/liblist.o \
	utils/brcm_nl.o \
	utils/utils.o \

IPC_OBJS = \
	ipc/comm.o \
	ipc/worker.o \
	ipc/msgqueue.o \
	ipc/comm_ubus.o

AGENT_OBJS = \
	core/steer_rules.o \
	core/agent_ubus.o \
	core/agent.o \
	core/agent_map.o \
	core/agent_tlv_generator.o \
	core/agent_cmdu_generator.o \
	core/config.o \
	core/main.o \
	core/plugin.o

LIBS = -lubus -lubox -ljson-c -lblobmsg_json -luci -lwifi-6 -leasy -pthread
LIBS += -I/usr/include/libnl3 -lnl-3 -lnl-route-3
LIBS += -rdynamic -ldl
LIBS += -lmaputils
LIBS += -lwsc

plugin_subdirs ?= $(wildcard plugins/*)
plugin_sofile = $(wildcard $(d)/*.so)
plugin_files = $(foreach d, $(plugin_subdirs), $(plugin_sofile))


.PHONY: all check clean plugins FORCE

all: $(EXECS) plugins utils/libeasyutils.so

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

mapagent: $(OBJS) $(IPC_OBJS) $(AGENT_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)


plugins:
	@echo "$(plugin_subdirs)"
	for i in $(plugin_subdirs); do [ -d $$i ] && $(MAKE) -C $$i all; done


utils/timer.o: utils/timer.c
	$(CC) $(CFLAGS) -fPIC -c -o $@ $<


utils/libeasyutils.so: utils/timer.o
	$(CC) $(CFLAGS) $(LDFLAGS) -shared \
		-Wl,-soname,libeasyutils.so -o $@ $^


check: FORCE
	@cppcheck --quiet --enable=all --inconclusive --std=c99 \
		--suppress=variableScope \
		--suppress=unusedVariable \
		--suppress=unreadVariable \
		--suppress=funcArgNamesDifferent \
		--suppress=unusedFunction \
		-I. -Iutils -Iagent -Icomm -Icontroller \
		. 2> cppcheck.out

test: CFLAGS += -fPIC
test: ${OBJS}
	${CC} ${LDFLAGS} -shared -o libmapagent.so ${OBJS} ${LIBS}

unit-test: coverage
	make -C ../test/cmocka unit-test MAPAGENT_LIB_DIR=$(PWD)

coverage: CFLAGS  += -g -O0 -fprofile-arcs -ftest-coverage -fPIC
coverage: LDFLAGS += --coverage
coverage: test mapagent
	$(foreach testprog, $(CODECOVERAGE_SRC), $(GCOV) $(testprog);)

clean:
	rm -f *.o *.so utils/*.o utils/*.so ipc/*.o core/*.o $(EXECS)
	for i in $(plugin_subdirs); do [ -d $$i ] && $(MAKE) -C $$i clean; done

FORCE:
