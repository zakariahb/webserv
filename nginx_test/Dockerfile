FROM nginx:alpine

COPY nginx.conf /etc/nginx/nginx.conf
COPY test.html /usr/share/nginx/html/test.html

EXPOSE 8001

CMD ["nginx", "-g", "daemon off;"]

