# xee のかな漢字変換に使う SKK サーバ（dbskkd-cdb と SKK-JISYO.L）。
# 辞書は EUC-JP で、xee の内部の文字コードと同じ。
#
#   docker build -t xee-skkserv skkserv
#   docker run -d --name xee-skkserv -p 127.0.0.1:1178:1178 xee-skkserv
#
FROM debian:bookworm-slim
RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    dbskkd-cdb skkdic-cdb socat \
 && rm -rf /var/lib/apt/lists/*
EXPOSE 1178
# dbskkd-cdb は inetd から起動される作りなので、socat で接続ごとに起動する。
CMD ["socat", "TCP-LISTEN:1178,reuseaddr,fork", "EXEC:/usr/sbin/dbskkd-cdb"]
