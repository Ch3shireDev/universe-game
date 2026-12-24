#pragma once
#define VK_USE_PLATFORM_XLIB_KHR
#include <vulkan/vulkan.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/XKBlib.h>
#include <X11/extensions/XInput2.h> // przed usunięciem nazwy Status, której używa
#undef None
#undef Status
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>
#define VKC(x) do{VkResult r_=(x);if(r_<0){if(r_==VK_ERROR_OUT_OF_DEVICE_MEMORY)fprintf(stderr,"Zabrakło pamięci karty graficznej. Zajmuje ją inny program: sprawdź poleceniem nvidia-smi.\n");fprintf(stderr,"Vulkan %d: %s:%d %s\n",r_,__FILE__,__LINE__,#x);std::exit(1);}}while(0)
struct Buf{VkBuffer b=0;VkDeviceMemory m=0;VkDeviceAddress a=0;void*p=nullptr;VkDeviceSize n=0;};
struct Img{VkImage i=0;VkDeviceMemory m=0;VkImageView v=0;uint32_t w=0,h=0;};
struct Gpu{
  VkInstance inst;VkPhysicalDevice pd;VkDevice d;VkQueue q;uint32_t qf;VkCommandPool pool;VkPhysicalDeviceMemoryProperties mp;float tsPeriod=1;bool rebar=false,ray=false;PFN_vkGetAccelerationStructureBuildSizesKHR asSizes;PFN_vkCreateAccelerationStructureKHR asCreate;PFN_vkDestroyAccelerationStructureKHR asFree;PFN_vkCmdBuildAccelerationStructuresKHR asBuild;PFN_vkCmdCopyAccelerationStructureKHR asCopy;PFN_vkCmdWriteAccelerationStructuresPropertiesKHR asWrite;PFN_vkGetAccelerationStructureDeviceAddressKHR asAddr;
  void init(bool window){
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};ai.apiVersion=VK_API_VERSION_1_3;ai.pApplicationName="Wszechswiat";const char*ie[]={"VK_KHR_surface","VK_KHR_xlib_surface"};
    VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ic.pApplicationInfo=&ai;ic.enabledExtensionCount=window?2:0;ic.ppEnabledExtensionNames=ie;VKC(vkCreateInstance(&ic,0,&inst));
    uint32_t n=0;vkEnumeratePhysicalDevices(inst,&n,0);std::vector<VkPhysicalDevice> v(n);vkEnumeratePhysicalDevices(inst,&n,v.data());pd=0;
    for(auto x:v){VkPhysicalDeviceProperties p;vkGetPhysicalDeviceProperties(x,&p);if(p.apiVersion<VK_API_VERSION_1_3)continue;if(!pd||p.deviceType==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU){pd=x;tsPeriod=p.limits.timestampPeriod;}}
    if(!pd){fprintf(stderr,"Brak karty graficznej z Vulkanem 1.3.\n");std::exit(1);}
    VkPhysicalDeviceProperties p;vkGetPhysicalDeviceProperties(pd,&p);printf("GPU: %s\n",p.deviceName);vkGetPhysicalDeviceMemoryProperties(pd,&mp);for(uint32_t i=0;i<mp.memoryTypeCount;i++){auto x=mp.memoryTypes[i];if((x.propertyFlags&7)==7&&mp.memoryHeaps[x.heapIndex].size>(2ull<<30))rebar=true;}
    vkGetPhysicalDeviceQueueFamilyProperties(pd,&n,0);std::vector<VkQueueFamilyProperties> qp(n);vkGetPhysicalDeviceQueueFamilyProperties(pd,&n,qp.data());qf=0;for(uint32_t i=0;i<n;i++)if((qp[i].queueFlags&3)==3){qf=i;break;}
    float pr=1;VkDeviceQueueCreateInfo qc{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};qc.queueFamilyIndex=qf;qc.queueCount=1;qc.pQueuePriorities=&pr;
    {uint32_t m=0;vkEnumerateDeviceExtensionProperties(pd,0,&m,0);std::vector<VkExtensionProperties> e(m);vkEnumerateDeviceExtensionProperties(pd,0,&m,e.data());for(auto&x:e)ray|=!strcmp(x.extensionName,"VK_KHR_ray_query");}
    VkPhysicalDeviceRayQueryFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};rq.rayQuery=1;VkPhysicalDeviceAccelerationStructureFeaturesKHR as{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR,&rq};as.accelerationStructure=1;
    VkPhysicalDeviceVulkan13Features f3{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,ray?&as:nullptr};f3.synchronization2=1;f3.dynamicRendering=1;f3.maintenance4=1;
    VkPhysicalDeviceVulkan12Features f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,&f3};f2.bufferDeviceAddress=1;f2.scalarBlockLayout=1;f2.hostQueryReset=1;
    VkPhysicalDeviceFeatures2 f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&f2};f.features.samplerAnisotropy=1;f.features.textureCompressionBC=1;f.features.depthClamp=1;f.features.tessellationShader=1;f.features.drawIndirectFirstInstance=1;
    std::vector<const char*> de;if(ray)de={"VK_KHR_acceleration_structure","VK_KHR_deferred_host_operations","VK_KHR_ray_query"};if(window)de.push_back("VK_KHR_swapchain");VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,&f};dc.queueCreateInfoCount=1;dc.pQueueCreateInfos=&qc;dc.enabledExtensionCount=uint32_t(de.size());dc.ppEnabledExtensionNames=de.data();VKC(vkCreateDevice(pd,&dc,0,&d));
    if(ray){
#define GP(x,n) x=reinterpret_cast<decltype(x)>(vkGetDeviceProcAddr(d,n))
    GP(asSizes,"vkGetAccelerationStructureBuildSizesKHR");GP(asCreate,"vkCreateAccelerationStructureKHR");GP(asFree,"vkDestroyAccelerationStructureKHR");GP(asBuild,"vkCmdBuildAccelerationStructuresKHR");GP(asCopy,"vkCmdCopyAccelerationStructureKHR");GP(asWrite,"vkCmdWriteAccelerationStructuresPropertiesKHR");GP(asAddr,"vkGetAccelerationStructureDeviceAddressKHR");
#undef GP
    }
    vkGetDeviceQueue(d,qf,0,&q);VkCommandPoolCreateInfo pc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};pc.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;pc.queueFamilyIndex=qf;VKC(vkCreateCommandPool(d,&pc,0,&pool));}
  uint32_t memType(uint32_t bits,VkMemoryPropertyFlags f){for(uint32_t i=0;i<mp.memoryTypeCount;i++)if((bits>>i&1)&&(mp.memoryTypes[i].propertyFlags&f)==f)return i;fprintf(stderr,"brak typu pamięci\n");std::exit(1);}
  VkDeviceMemory alloc(VkMemoryRequirements r,VkMemoryPropertyFlags f,bool addr){VkMemoryAllocateFlagsInfo fi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};fi.flags=VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;VkMemoryAllocateInfo a{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,addr?&fi:nullptr};a.allocationSize=r.size;a.memoryTypeIndex=memType(r.memoryTypeBits,f);VkDeviceMemory m;VKC(vkAllocateMemory(d,&a,0,&m));return m;}
  Buf buf(VkDeviceSize n,VkBufferUsageFlags u,bool host=false,bool cached=false){Buf b;b.n=std::max<VkDeviceSize>(n,64);VkBufferCreateInfo c{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};c.size=b.n;c.usage=u|VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT;VKC(vkCreateBuffer(d,&c,0,&b.b));VkMemoryRequirements r;vkGetBufferMemoryRequirements(d,b.b,&r);
    b.m=alloc(r,host?((cached||!rebar?0:VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)|VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT|(cached?VK_MEMORY_PROPERTY_HOST_CACHED_BIT:0)):VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,true);vkBindBufferMemory(d,b.b,b.m,0);if(host)vkMapMemory(d,b.m,0,VK_WHOLE_SIZE,0,&b.p);VkBufferDeviceAddressInfo ai{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};ai.buffer=b.b;b.a=vkGetBufferDeviceAddress(d,&ai);return b;}
  void free(Buf&b){vkDestroyBuffer(d,b.b,0);vkFreeMemory(d,b.m,0);b=Buf{};}
  void once(const std::function<void(VkCommandBuffer)>&f){VkCommandBufferAllocateInfo a{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};a.commandPool=pool;a.commandBufferCount=1;VkCommandBuffer c;vkAllocateCommandBuffers(d,&a,&c);VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};vkBeginCommandBuffer(c,&b);f(c);VKC(vkEndCommandBuffer(c));VkSubmitInfo s{VK_STRUCTURE_TYPE_SUBMIT_INFO};s.commandBufferCount=1;s.pCommandBuffers=&c;VKC(vkQueueSubmit(q,1,&s,0));VKC(vkQueueWaitIdle(q));vkFreeCommandBuffers(d,pool,1,&c);}
  Buf upload(const void*p,VkDeviceSize n,VkBufferUsageFlags u){Buf s=buf(n,VK_BUFFER_USAGE_TRANSFER_SRC_BIT,true);memcpy(s.p,p,n);Buf b=buf(n,u);once([&](VkCommandBuffer c){VkBufferCopy r{0,0,n};vkCmdCopyBuffer(c,s.b,b.b,1,&r);});free(s);return b;}
  Img img(uint32_t w,uint32_t h,VkFormat f,VkImageUsageFlags u,uint32_t mips=1,VkImageAspectFlags asp=VK_IMAGE_ASPECT_COLOR_BIT,uint32_t dep=1,VkSampleCountFlagBits ms=VK_SAMPLE_COUNT_1_BIT){Img o;o.w=w;o.h=h;VkImageCreateInfo c{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};c.imageType=dep>1?VK_IMAGE_TYPE_3D:VK_IMAGE_TYPE_2D;c.format=f;c.extent={w,h,dep};c.mipLevels=mips;c.arrayLayers=1;c.samples=ms;c.usage=u;VKC(vkCreateImage(d,&c,0,&o.i));VkMemoryRequirements r;vkGetImageMemoryRequirements(d,o.i,&r);o.m=alloc(r,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,false);vkBindImageMemory(d,o.i,o.m,0);VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};v.image=o.i;v.viewType=dep>1?VK_IMAGE_VIEW_TYPE_3D:VK_IMAGE_VIEW_TYPE_2D;v.format=f;v.subresourceRange={asp,0,mips,0,1};VKC(vkCreateImageView(d,&v,0,&o.v));return o;}
  void free(Img&i){if(!i.i)return;vkDestroyImageView(d,i.v,0);vkDestroyImage(d,i.i,0);vkFreeMemory(d,i.m,0);i=Img{};}
  static void barrier(VkCommandBuffer c,VkImage i,VkImageLayout a,VkImageLayout b,uint32_t mip=0,uint32_t n=VK_REMAINING_MIP_LEVELS,VkImageAspectFlags asp=VK_IMAGE_ASPECT_COLOR_BIT){VkImageMemoryBarrier m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};m.srcAccessMask=VK_ACCESS_MEMORY_WRITE_BIT;m.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;m.oldLayout=a;m.newLayout=b;m.srcQueueFamilyIndex=m.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;m.image=i;m.subresourceRange={asp,mip,n,0,1};vkCmdPipelineBarrier(c,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,0,0,0,1,&m);}
  static void sync(VkCommandBuffer c){VkMemoryBarrier m{VK_STRUCTURE_TYPE_MEMORY_BARRIER};m.srcAccessMask=VK_ACCESS_MEMORY_WRITE_BIT;m.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;vkCmdPipelineBarrier(c,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,1,&m,0,0,0,0);}
  static void recUpload(VkCommandBuffer c,Img&t,const Buf&s,uint32_t mips){const uint32_t w=t.w,h=t.h;barrier(c,t.i,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);VkBufferImageCopy r{};r.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};r.imageExtent={w,h,1};vkCmdCopyBufferToImage(c,s.b,t.i,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&r);int a=w,b=h;
      for(uint32_t m=1;m<mips;m++){barrier(c,t.i,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,m-1,1);int a2=std::max(1,a/2),b2=std::max(1,b/2);VkImageBlit k{};k.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,m-1,0,1};k.srcOffsets[1]={a,b,1};k.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,m,0,1};k.dstOffsets[1]={a2,b2,1};vkCmdBlitImage(c,t.i,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,t.i,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&k,VK_FILTER_LINEAR);a=a2;b=b2;}
      if(mips>1)barrier(c,t.i,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,0,mips-1);barrier(c,t.i,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,mips-1,1);}
  // tablica tekstur skompresowanych (16 bajtów na blok 4x4): w buforze stopień za stopniem, w każdym wszystkie warstwy
  Img layers(const Buf&s,size_t&at,uint32_t size,uint32_t n,uint32_t mips,VkFormat f){Img o;o.w=o.h=size;VkImageCreateInfo c{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};c.imageType=VK_IMAGE_TYPE_2D;c.format=f;c.extent={size,size,1};c.mipLevels=mips;c.arrayLayers=n;c.samples=VK_SAMPLE_COUNT_1_BIT;c.usage=VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT;VKC(vkCreateImage(d,&c,0,&o.i));VkMemoryRequirements r;vkGetImageMemoryRequirements(d,o.i,&r);o.m=alloc(r,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,false);vkBindImageMemory(d,o.i,o.m,0);
    VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};v.image=o.i;v.viewType=VK_IMAGE_VIEW_TYPE_2D_ARRAY;v.format=f;v.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,mips,0,n};VKC(vkCreateImageView(d,&v,0,&o.v));std::vector<VkBufferImageCopy> q;for(uint32_t m=0;m<mips;m++){uint32_t e=std::max(1u,size>>m);VkBufferImageCopy k{};k.bufferOffset=at;k.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,m,0,n};k.imageExtent={e,e,1};q.push_back(k);at+=size_t((e+3)/4)*((e+3)/4)*16*n;}
    once([&](VkCommandBuffer b){VkImageMemoryBarrier w{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};w.srcQueueFamilyIndex=w.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;w.image=o.i;w.subresourceRange=v.subresourceRange;w.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;w.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;vkCmdPipelineBarrier(b,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,0,0,0,1,&w);vkCmdCopyBufferToImage(b,s.b,o.i,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,mips,q.data());
      w.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;w.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;w.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;w.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;vkCmdPipelineBarrier(b,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,0,0,0,1,&w);});return o;}
  // tekstura z pełnym łańcuchem mipmap
  Img texture(uint32_t w,uint32_t h,VkFormat f,const void*px,size_t bpp){uint32_t mips=1;for(uint32_t s=std::max(w,h);s>1;s>>=1)mips++;Img t=img(w,h,f,VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT,mips);Buf s=buf(size_t(w)*h*bpp,VK_BUFFER_USAGE_TRANSFER_SRC_BIT,true);memcpy(s.p,px,size_t(w)*h*bpp);
    once([&](VkCommandBuffer c){recUpload(c,t,s,mips);});free(s);return t;}
};
