#!/bin/bash
# Erzeugt aus dem laufenden Roboter-Pi ein flashbares Image (~/studica-vmx.img, 8 GB).
# Aufruf auf dem Pi:  sudo bash build-image.sh
# Danach auf dem Laptop komprimieren:  ssh vmx@<IP> 'cat studica-vmx.img' | xz -T0 -6 > studica-vmx.img.xz
# Ausgeschlossen werden SSH-Schlüssel, Verlauf, Logs und der Cloud-Init-Zustand (läuft beim ersten Start neu).
# Das Standardpasswort im Image ist "password" (Benutzer vmx).
set -ex
IMG=/home/vmx/studica-vmx.img
M=/mnt/img
rm -f $IMG; truncate -s 8G $IMG
sfdisk $IMG <<EOF
label: dos
start=2048, size=1048576, type=c, bootable
type=83
EOF
LOOP=$(losetup -fP --show $IMG)
trap 'umount -R $M 2>/dev/null; losetup -d $LOOP 2>/dev/null' EXIT
mkfs.vfat -F32 -n system-boot ${LOOP}p1
mkfs.ext4 -q -L writable -F ${LOOP}p2
mkdir -p $M; mount ${LOOP}p2 $M; mkdir -p $M/boot/firmware; mount ${LOOP}p1 $M/boot/firmware
rsync -aAXHx --numeric-ids \
  --exclude='/dev/*' --exclude='/proc/*' --exclude='/sys/*' --exclude='/run/*' --exclude='/tmp/*' --exclude='/mnt/*' --exclude='/media/*' \
  --exclude='/lost+found' --exclude='/swap.img' --exclude='/var/tmp/*' --exclude='/var/log/*' --exclude='/var/lib/cloud/*' \
  --exclude='/var/cache/apt/archives/*.deb' --exclude='/var/lib/apt/lists/*' --exclude='/etc/ssh/ssh_host_*' \
  --exclude='/etc/netplan/50-cloud-init.yaml' --exclude='/etc/machine-id' --exclude='/root/*' --exclude='/root/.*' \
  --exclude='/home/vmx/.ssh' --exclude='/home/vmx/.bash_history' --exclude='/home/vmx/.cache' --exclude='/home/vmx/.sudo_as_admin_successful' \
  --exclude='/home/vmx/*.log' --exclude='/home/vmx/*.sh' --exclude='/home/vmx/hal' --exclude='/home/vmx/studica-vmx.img*' \
  / $M/
rsync -rtD --no-o --no-g --no-p /boot/firmware/ $M/boot/firmware/
: > $M/etc/machine-id
ln -sf /dev/null $M/etc/systemd/system/systemd-networkd-wait-online.service
rm -f $M/etc/shadow- $M/etc/gshadow- $M/etc/passwd- $M/etc/group-
mkdir -p $M/var/lib/cloud $M/var/log
# Standardpasswort wie bei Studica
H=$(openssl passwd -5 password)
sed -i "s|^  passwd: .*|  passwd: $H|" $M/boot/firmware/user-data
echo "vmx:password" | chpasswd -R $M
grep -q studica_ws/install $M/home/vmx/.bashrc || echo '[ -f ~/studica_ws/install/setup.bash ] && source ~/studica_ws/install/setup.bash' >> $M/home/vmx/.bashrc
sync
df -h $M | tail -1
grep -c . $M/etc/shadow; grep '^vmx' $M/etc/shadow | cut -c1-20
ls $M/home/vmx $M/etc/ssh | head -30
umount -R $M
e2fsck -fn ${LOOP}p2 | tail -2
losetup -d $LOOP; trap - EXIT
ls -l $IMG
echo IMG_DONE
