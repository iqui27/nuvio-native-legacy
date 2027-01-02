package main

// O Android 11 e mais novos nao deixam um app usar o netlink, e o net.Interfaces do Go falha.
// O getifaddrs da libc continua valendo.

/*
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
static int familia(struct ifaddrs *i) { return i->ifa_addr ? i->ifa_addr->sa_family : 0; }
static void *ip(struct sockaddr *a) { return a->sa_family == AF_INET ? (void *)&((struct sockaddr_in *)a)->sin_addr : (void *)&((struct sockaddr_in6 *)a)->sin6_addr; }
*/
import "C"

import (
	"errors"
	"net"
	"unsafe"

	"tailscale.com/net/netmon"
)

func init() { netmon.RegisterInterfaceGetter(redes) }

func redes() ([]netmon.Interface, error) {
	var lista *C.struct_ifaddrs
	if C.getifaddrs(&lista) != 0 {
		return nil, errors.New("getifaddrs")
	}
	defer C.freeifaddrs(lista)
	var ordem []string
	por := map[string]*netmon.Interface{}
	for i := lista; i != nil; i = i.ifa_next {
		nome := C.GoString(i.ifa_name)
		r := por[nome]
		if r == nil {
			f := net.Flags(0)
			for _, x := range []struct {
				c C.uint
				g net.Flags
			}{{C.IFF_UP, net.FlagUp}, {C.IFF_BROADCAST, net.FlagBroadcast}, {C.IFF_LOOPBACK, net.FlagLoopback}, {C.IFF_POINTOPOINT, net.FlagPointToPoint}, {C.IFF_MULTICAST, net.FlagMulticast}, {C.IFF_RUNNING, net.FlagRunning}} {
				if i.ifa_flags&x.c != 0 {
					f |= x.g
				}
			}
			r = &netmon.Interface{Interface: &net.Interface{Index: int(C.if_nametoindex(i.ifa_name)), MTU: 1500, Name: nome, Flags: f}, AltAddrs: []net.Addr{}}
			por[nome] = r
			ordem = append(ordem, nome)
		}
		n := 0
		switch C.familia(i) {
		case C.AF_INET:
			n = 4
		case C.AF_INET6:
			n = 16
		}
		if n == 0 || i.ifa_netmask == nil {
			continue
		}
		r.AltAddrs = append(r.AltAddrs, &net.IPNet{IP: C.GoBytes(C.ip(i.ifa_addr), C.int(n)), Mask: C.GoBytes(unsafe.Pointer(mascara(i.ifa_netmask, n)), C.int(n))})
	}
	var o []netmon.Interface
	for _, n := range ordem {
		o = append(o, *por[n])
	}
	return o, nil
}

// O bionic nem sempre preenche a familia da mascara: vale a do endereco.
func mascara(m *C.struct_sockaddr, n int) unsafe.Pointer {
	if n == 4 {
		return unsafe.Pointer(&(*C.struct_sockaddr_in)(unsafe.Pointer(m)).sin_addr)
	}
	return unsafe.Pointer(&(*C.struct_sockaddr_in6)(unsafe.Pointer(m)).sin6_addr)
}
