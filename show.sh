watch -n 2 '
ts=$(date "+%F %T");

sharing=$(cat /sys/kernel/mm/ksm/pages_sharing)
shared=$(cat /sys/kernel/mm/ksm/pages_shared)
saved_MB=$(((sharing - shared) * 4 / 1024))
full_scans=$(cat /sys/kernel/mm/ksm/full_scans)

echo "[$ts] sharing=$sharing shared=$shared saved_MB=${saved_MB}MB full_scans=$full_scans"

echo "$ts $saved_MB" >> statistic.txt
'
