#ifndef ETHERKIT_SHELL_PORT_H_
#define ETHERKIT_SHELL_PORT_H_

/* Call once after UART0 is open. Poll from the bare-metal main loop.
 * Commands execute in foreground context; never call these from an ISR.
 */
void shell_port_init(void);
void shell_port_poll(void);

#endif /* ETHERKIT_SHELL_PORT_H_ */
