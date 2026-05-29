import { fileURLToPath, URL } from 'node:url'

import { defineConfig } from 'vite'
import AutoImport from 'unplugin-auto-import/vite'
import Components from 'unplugin-vue-components/vite'
import { ElementPlusResolver } from 'unplugin-vue-components/resolvers'
import vue from '@vitejs/plugin-vue'

// https://vite.dev/config/
export default defineConfig({
  plugins: [
    vue(),
    AutoImport({
      resolvers: [ElementPlusResolver()],
    }),
    Components({
      resolvers: [ElementPlusResolver()],
    }),
  ],
  resolve: {
    alias: {
      '@': fileURLToPath(new URL('./src', import.meta.url))
    },
  },
  assetsInclude:['**/*.pdf', '**/*.ttf'],
  build: {
    rollupOptions: {
      output: {
        assetFileNames: (assetInfo) => {
          if (/\.(ttf|woff|woff2|eot|otf)$/i.test(assetInfo.name)) {
            return 'assets/fonts/[name]-[hash][extname]'; // 字体文件路径
          }
          if (/\.pdf$/i.test(assetInfo.name)) {
            return 'assets/pdf/[name]-[hash][extname]'; // PDF 文件路径
          }
          return 'assets/[name]-[hash][extname]'; // 默认路径
        },
      },
    },
  },
})





