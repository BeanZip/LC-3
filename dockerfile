FROM gcc:14.2.0 AS builder

WORKDIR /app

COPY . .

RUN gcc -std=c11 -O2 -Iinclude src/*.c -o lc3.exe 

FROM alpine:latest

WORKDIR /root/

COPY --from=builder /app/lc3.exe .

ENTRYPOINT ["./lc3.exe"]