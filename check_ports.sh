#!/bin/bash

LOG_FILE="port_debug.log"

echo "=== Port Debug Report ($(date)) ===" > $LOG_FILE
echo "" >> $LOG_FILE

echo "--- LSOF (Processes using ports 8081, 8082) ---" >> $LOG_FILE
lsof -i :8081 -i :8082 >> $LOG_FILE 2>&1
echo "" >> $LOG_FILE

echo "--- NETSTAT (Listen sockets) ---" >> $LOG_FILE
netstat -an | grep -E "8081|8082" | grep LISTEN >> $LOG_FILE
echo "" >> $LOG_FILE

echo "--- NETSTAT (TIME_WAIT count) ---" >> $LOG_FILE
echo "Total TIME_WAIT connections: $(netstat -an | grep TIME_WAIT | wc -l)" >> $LOG_FILE
echo "" >> $LOG_FILE

echo "Report saved to $LOG_FILE"
cat $LOG_FILE
