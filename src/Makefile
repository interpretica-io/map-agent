EXECS = mapagent
CFLAGS+=-I. -Iinclude -Iutils -Icore -Iipc -D_GNU_SOURCE
CFLAGS+= -g -Wall

OBJS = \
	utils/debug.o \
	utils/liblist.o \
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
	core/config.o \
	core/main.o

#LIBS = -lubus -lubox -ljson-c -lblobmsg_json -luci -lwifi-5 -leasy -pthread
LIBS = -lubus -lubox -ljson-c -lblobmsg_json -luci -lwifi-5 -pthread

.PHONY: all check clean FORCE

all: $(EXECS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

mapagent: $(OBJS) $(IPC_OBJS) $(AGENT_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)

check: FORCE
	@cppcheck --quiet --enable=all --inconclusive --std=c99 \
		--suppress=variableScope \
		--suppress=unusedVariable \
		--suppress=unreadVariable \
		--suppress=funcArgNamesDifferent \
		--suppress=unusedFunction \
		-I. -Iutils -Iagent -Icomm -Icontroller \
		. 2> cppcheck.out

clean:
	rm -f *.o utils/*.o ipc/*.o core/*.o $(EXECS)

FORCE:
