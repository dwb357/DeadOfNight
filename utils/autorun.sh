#!/bin/csh
#

# we want coredumps
limit	coredumpsize	unlimited
limit	datasize	64M

# let other's in group read files too
umask	2

# default options
set PORT=5000
set FLAGS=''

# process arguments?
while ($#argv > 0)
  if (X$argv[1] == X"-port") then
    shift argv
    set PORT = $argv[1]
    shift argv
  endif
end

set path = (`pwd`/bin $path)

while (1)

  # log file shuffle
  if ( -f syslog ) then
    rm -f log/syslog.1.gz
    mv -f log/syslog.2.gz log/syslog.1.gz
    mv -f log/syslog.3.gz log/syslog.2.gz
    mv -f log/syslog.4.gz log/syslog.3.gz
    mv -f log/syslog.5.gz log/syslog.4.gz
    mv -f log/syslog.6.gz log/syslog.5.gz
    mv -f syslog          log/syslog.6
    gzip                  log/syslog.6
  endif

  # back up player files
  tar czf lib/players/`date '+%Y%m%d.%H%M'`.tgz -C lib players.d >& syslog

  echo "autoscript starting game `date`" >& syslog

  # make sure tinyworld.* files are up to date   
  make -C lib >>& syslog

  # give the mud server a shot
  dmserver $FLAGS $PORT >>& syslog
  set ret = $status

  find lib/players.d -name \*.tmp -print | xargs rm -f

  if ($ret == 0) then
    echo "Nightrun terminating." >> syslog
    exit
  else
    sleep 5
  end

end
