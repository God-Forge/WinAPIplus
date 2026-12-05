#!/bin/bash
# 让 WSL 通过 Windows 侧的 Watt Toolkit（监听 0.0.0.0:443）访问 GitHub
# WSL 默认继承 Windows 的 hosts（github.com -> 127.0.0.1），这里改指 Windows host。
set -e

WINHOST=$(ip route | awk '/default/ {print $3}')
echo "Windows host: $WINHOST"

if [ -z "$WINHOST" ]; then
    echo "未能获取 Windows host 地址"
    exit 1
fi

# 删掉所有指向 127.0.0.1 的 github 域名
sudo sed -i '/^127\.0\.0\.1[[:space:]]\+\(.*\.\)\?github\(usercontent\)\?\(\.com\)\?/d' /etc/hosts

for d in github.com api.github.com codeload.github.com; do
    sudo sed -i "/[[:space:]]${d}\$/d" /etc/hosts
    echo "$WINHOST $d" | sudo tee -a /etc/hosts >/dev/null
done

echo "--- 当前解析 ---"
getent hosts github.com
getent hosts api.github.com
