/*
 *  linux/mm/page_alloc.c
 *
 *  Manages the free list, the system allocates free pages here.
 *  Note that kmalloc() lives in slab.c
 *
 *  Copyright (C) 1991, 1992, 1993, 1994  Linus Torvalds
 *  Swap reorganised 29.12.95, Stephen Tweedie
 *  Support of BIGMEM added by Gerhard Wichert, Siemens AG, July 1999
 *  Reshaped it to be a zoned allocator, Ingo Molnar, Red Hat, 1999
 *  Discontiguous memory support, Kanoj Sarcar, SGI, Nov 1999
 *  Zone balancing, Kanoj Sarcar, SGI, Jan 2000
 *  Per cpu hot/cold page lists, bulk allocation, Martin J. Bligh, Sept 2002
 *          (lots of bits borrowed from Ingo Molnar & Andrew Morton)
 */

// 文件：linux/mm/page_alloc.c
// 内存页分配器的核心文件。
// 管理空闲页列表（free list），系统从此分配空闲页。
// 注意：kmalloc() 相关的实现在 slab.c 中。

#include <linux/stddef.h>        // 标准定义，如 NULL
#include <linux/mm.h>            // 内存管理核心结构和宏
#include <linux/swap.h>          // 交换（Swap）相关定义
#include <linux/interrupt.h>     // 中断相关定义
#include <linux/pagemap.h>       // 页映射（Page Mapping）相关
#include <linux/jiffies.h>       // jiffies (内核时间滴答)
#include <linux/bootmem.h>       // 引导内存分配器（Bootmem）
#include <linux/memblock.h>      // memblock 内存分配器
#include <linux/compiler.h>      // 编译器相关的宏
#include <linux/kernel.h>        // 内核核心定义
#include <linux/kmemcheck.h>     // 内核内存检查工具
#include <linux/module.h>        // 模块支持
#include <linux/suspend.h>       // 系统挂起/休眠相关
#include <linux/pagevec.h>       // 页向量（page vector）用于批量操作
#include <linux/blkdev.h>       // 块设备相关
#include <linux/slab.h>          // slab 分配器相关
#include <linux/ratelimit.h>     // 速率限制（如打印警告信息）
#include <linux/oom.h>           // 内存溢出（Out-of-Memory）杀手相关
#include <linux/notifier.h>      // 通知链（Notifier chain）
#include <linux/topology.h>      // 系统拓扑结构（NUMA, CPU等）
#include <linux/sysctl.h>        // sysctl 接口相关
#include <linux/cpu.h>           // CPU相关定义
#include <linux/cpuset.h>        // CPU集合（cpuset）相关
#include <linux/memory_hotplug.h> // 内存热插拔相关
#include <linux/nodemask.h>      // 节点掩码
#include <linux/vmalloc.h>       // vmalloc 相关
#include <linux/vmstat.h>        // 虚拟内存统计
#include <linux/mempolicy.h>     // 内存策略（NUMA）
#include <linux/stop_machine.h>  // stop_machine 机制
#include <linux/sort.h>          // 排序函数
#include <linux/pfn.h>           // PFN (Page Frame Number) 相关
#include <linux/backing-dev.h>   // 后备设备（Backing Device）相关
#include <linux/fault-inject.h>  // 故障注入（Fault Injection）
#include <linux/page-isolation.h> // 页隔离
#include <linux/page_cgroup.h>   // cgroup 页控制
#include <linux/debugobjects.h>  // 调试对象
#include <linux/kmemleak.h>      // 内存泄漏检测
#include <linux/memory.h>        // 内存相关宏和函数
#include <linux/compaction.h>    // 内存碎片整理（Compaction）
#include <trace/events/kmem.h>   // 内核内存事件追踪
#include <linux/ftrace_event.h>  // ftrace 事件
#include <linux/memcontrol.h>    // 内存控制
#include <linux/prefetch.h>      // 预取指令
#include <linux/page-debug-flags.h> // 页调试标志

#include <asm/tlbflush.h>      // TLB 刷新
#include <asm/div64.h>         // 64位除法
#include "internal.h"          // MM 内部头文件

#ifdef CONFIG_USE_PERCPU_NUMA_NODE_ID
// 每个 CPU 对应的 NUMA 节点 ID
DEFINE_PER_CPU(int, numa_node);
EXPORT_PER_CPU_SYMBOL(numa_node);
#endif

#ifdef CONFIG_HAVE_MEMORYLESS_NODES
/*
 * N.B., Do NOT reference the '_numa_mem_' per cpu variable directly.
 * It will not be defined when CONFIG_HAVE_MEMORYLESS_NODES is not defined.
 * Use the accessor functions set_numa_mem(), numa_mem_id() and cpu_to_mem()
 * defined in <linux/topology.h>.
 */
// _numa_mem_：内核的“本地内存”节点。
// 注意：不要直接引用此变量，应使用 <linux/topology.h> 中定义的访问函数。
DEFINE_PER_CPU(int, _numa_mem_);        /* Kernel "local memory" node */
EXPORT_PER_CPU_SYMBOL(_numa_mem_);
#endif

/*
 * Array of node states.
 */
// node_states：节点状态数组，描述了每个节点集的属性。
nodemask_t node_states[NR_NODE_STATES] __read_mostly = {
     [N_POSSIBLE] = NODE_MASK_ALL,            // 可能存在的所有节点
     [N_ONLINE] = { { [0] = 1UL } },         // 默认情况下，至少节点0是在线的
#ifndef CONFIG_NUMA
     [N_NORMAL_MEMORY] = { { [0] = 1UL } }, // 节点0包含普通内存
#ifdef CONFIG_HIGHMEM
     [N_HIGH_MEMORY] = { { [0] = 1UL } },   // 节点0包含高端内存
#endif
     [N_CPU] = { { [0] = 1UL } },            // 节点0包含CPU
#endif  /* NUMA */
};
EXPORT_SYMBOL(node_states);

// 系统中的总物理内存页数（包括高端内存）
unsigned long totalram_pages __read_mostly;
// 为紧急情况保留的总页数
unsigned long totalreserve_pages __read_mostly;
/*
 * When calculating the number of globally allowed dirty pages, there
 * is a certain number of per-zone reserves that should not be
 * considered dirtyable memory.  This is the sum of those reserves
 * over all existing zones that contribute dirtyable memory.
 */
// dirty_balance_reserve：在计算全局允许的脏页数时，不应计入的每区（per-zone）保留内存之和。
unsigned long dirty_balance_reserve __read_mostly;

// percpu 页列表的比例
int percpu_pagelist_fraction;
// 全局允许的 GFP 掩码，限制可以使用的分配标志
gfp_t gfp_allowed_mask __read_mostly = GFP_BOOT_MASK;

#ifdef CONFIG_PM_SLEEP
/*
 * The following functions are used by the suspend/hibernate code to temporarily
 * change gfp_allowed_mask in order to avoid using I/O during memory allocations
 * while devices are suspended.  To avoid races with the suspend/hibernate code,
 * they should always be called with pm_mutex held (gfp_allowed_mask also should
 * only be modified with pm_mutex held, unless the suspend/hibernate code is
 * guaranteed not to run in parallel with that modification).
 */

static gfp_t saved_gfp_mask; // 保存原始的 gfp_allowed_mask

// 恢复原始的 gfp_allowed_mask
void pm_restore_gfp_mask(void)
{
    WARN_ON(!mutex_is_locked(&pm_mutex)); // 必须持有 pm_mutex
    if (saved_gfp_mask) {
        gfp_allowed_mask = saved_gfp_mask; // 恢复
        saved_gfp_mask = 0;
    }
}

// 限制 gfp_allowed_mask，禁止涉及 I/O 或文件系统的分配
void pm_restrict_gfp_mask(void)
{
    WARN_ON(!mutex_is_locked(&pm_mutex)); // 必须持有 pm_mutex
    WARN_ON(saved_gfp_mask);              // 确保没有重复调用
    saved_gfp_mask = gfp_allowed_mask;     // 保存当前掩码
    gfp_allowed_mask &= ~GFP_IOFS;         // 移除 GFP_IOFS (包含 GFP_IO | GFP_FS) 标志
}

// 检查存储设备是否被挂起 (通过检查 gfp_allowed_mask 是否受限)
bool pm_suspended_storage(void)
{
    if ((gfp_allowed_mask & GFP_IOFS) == GFP_IOFS)
        return false; // 如果 GFP_IOFS 仍在允许的掩码中，则未受限
    return true;      // 否则已受限（存储设备可能已挂起）
}
#endif /* CONFIG_PM_SLEEP */

#ifdef CONFIG_HUGETLB_PAGE_SIZE_VARIABLE
// 页块（pageblock）的阶（order），用于大页/迁移类型分组
int pageblock_order __read_mostly;
#endif

// 内部函数声明：释放页（页是否 OK）
static void __free_pages_ok(struct page *page, unsigned int order);

/*
 * results with 256, 32 in the lowmem_reserve sysctl:
 *  1G machine -> (16M dma, 800M-16M normal, 1G-800M high)
 *  1G machine -> (16M dma, 784M normal, 224M high)
 *  NORMAL allocation will leave 784M/256 of ram reserved in the ZONE_DMA
 *  HIGHMEM allocation will leave 224M/32 of ram reserved in ZONE_NORMAL
 *  HIGHMEM allocation will (224M+784M)/256 of ram reserved in ZONE_DMA
 *
 * TBD: should special case ZONE_DMA32 machines here - in those we normally
 * don't need any ZONE_NORMAL reservation
 */
// sysctl_lowmem_reserve_ratio：低内存保留比例，用于防止高阶区域耗尽低阶区域的内存。
// 当从一个区（Zone）分配内存时，会检查下一个区是否保留了足够的内存。
int sysctl_lowmem_reserve_ratio[MAX_NR_ZONES-1] = {
#ifdef CONFIG_ZONE_DMA
      256, // ZONE_NORMAL/ZONE_DMA32 分配时，ZONE_DMA 保留总内存的 1/256
#endif
#ifdef CONFIG_ZONE_DMA32
      256, // ZONE_NORMAL/ZONE_HIGHMEM 分配时，ZONE_DMA32 保留总内存的 1/256
#endif
#ifdef CONFIG_HIGHMEM
      32,  // ZONE_HIGHMEM 分配时，ZONE_NORMAL 保留总内存的 1/32
#endif
      32,  // 最后的区域保留（如果没有 HIGHMEM，则 ZONE_NORMAL 保留 1/32）
};

EXPORT_SYMBOL(totalram_pages);

// 内存区（Zone）名称数组
static char * const zone_names[MAX_NR_ZONES] = {
#ifdef CONFIG_ZONE_DMA
      "DMA",     // 0-16MB
#endif
#ifdef CONFIG_ZONE_DMA32
      "DMA32",   // 0-4GB (在64位系统上)
#endif
      "Normal",  // 可被内核直接映射的内存
#ifdef CONFIG_HIGHMEM
      "HighMem", // 需要映射才能访问的内存
#endif
      "Movable", // 可移动区域，用于可回收的内存
};

// 系统保持的最小空闲内存（以 KB 为单位）
int min_free_kbytes = 1024;

// 仅在内存初始化时使用的数据：内核页数、所有页数、DMA保留页数
static unsigned long __meminitdata nr_kernel_pages;
static unsigned long __meminitdata nr_all_pages;
static unsigned long __meminitdata dma_reserve;

#ifdef CONFIG_HAVE_MEMBLOCK_NODE_MAP
// 体系结构定义的区域可能 PFN 范围（最低/最高）
static unsigned long __meminitdata arch_zone_lowest_possible_pfn[MAX_NR_ZONES];
static unsigned long __meminitdata arch_zone_highest_possible_pfn[MAX_NR_ZONES];
// 引导时要求的内核核心内存和可移动核心内存
static unsigned long __initdata required_kernelcore;
static unsigned long __initdata required_movablecore;
// 每个节点的可移动区域的起始 PFN
static unsigned long __meminitdata zone_movable_pfn[MAX_NUMNODES];

/* movable_zone is the "real" zone pages in ZONE_MOVABLE are taken from */
// movable_zone：ZONE_MOVABLE 区域实际页来自的“真实”区域（如 Normal 或 HighMem）的 ID
int movable_zone;
EXPORT_SYMBOL(movable_zone);
#endif /* CONFIG_HAVE_MEMBLOCK_NODE_MAP */

#if MAX_NUMNODES > 1
// 节点 ID 的数量
int nr_node_ids __read_mostly = MAX_NUMNODES;
// 在线节点的数量
int nr_online_nodes __read_mostly = 1;
EXPORT_SYMBOL(nr_node_ids);
EXPORT_SYMBOL(nr_online_nodes);
#endif

// 禁用页按可移动性分组的标志
int page_group_by_mobility_disabled __read_mostly;

// 设置页块的迁移类型
static void set_pageblock_migratetype(struct page *page, int migratetype)
{
    // 如果禁用了按可移动性分组，且迁移类型是 PCPTYPES (即 UNMOVABLE/RECLAIMABLE/MOVABLE 之一)
    if (unlikely(page_group_by_mobility_disabled &&
             migratetype < MIGRATE_PCPTYPES))
        migratetype = MIGRATE_UNMOVABLE; // 强制设置为不可移动

    // 使用位图设置页块（pageblock）的标志，范围从 PB_migrate 到 PB_migrate_end
    set_pageblock_flags_group(page, (unsigned long)migratetype,
                     PB_migrate, PB_migrate_end);
}

// OOM (内存溢出) 杀手是否被禁用
bool oom_killer_disabled __read_mostly;

#ifdef CONFIG_DEBUG_VM
// 检查页是否在区域边界之外 (zone->zone_start_pfn 到 zone->zone_start_pfn + zone->spanned_pages)
static int page_outside_zone_boundaries(struct zone *zone, struct page *page)
{
    int ret = 0;
    unsigned seq;
    unsigned long pfn = page_to_pfn(page);

    do {
        seq = zone_span_seqbegin(zone); // 获取序列号，用于无锁读取
        if (pfn >= zone->zone_start_pfn + zone->spanned_pages)
            ret = 1; // PFN 高于区域末尾
        else if (pfn < zone->zone_start_pfn)
            ret = 1; // PFN 低于区域起始
    } while (zone_span_seqretry(zone, seq)); // 检查是否发生并发修改，需要重试

    return ret;
}

// 检查页的一致性 (PFN是否有效且页所属区域是否与给定区域一致)
static int page_is_consistent(struct zone *zone, struct page *page)
{
    if (!pfn_valid_within(page_to_pfn(page)))
        return 0; // PFN 不在内存页帧范围
    if (zone != page_zone(page))
        return 0; // 页所属区域与给定区域不匹配

    return 1;
}
/*
 * Temporary debugging check for pages not lying within a given zone.
 */
// 检查页是否在给定区域的错误范围内
static int bad_range(struct zone *zone, struct page *page)
{
    if (page_outside_zone_boundaries(zone, page))
        return 1; // 检查页是否在区域 PFN 范围内
    if (!page_is_consistent(zone, page))
        return 1; // 检查页的 PFN 有效性和区域一致性

    return 0;
}
#else
// 如果未启用 CONFIG_DEBUG_VM，则 bad_range 总是返回 0
static inline int bad_range(struct zone *zone, struct page *page)
{
    return 0;
}
#endif

// 处理坏页（页状态错误）
static void bad_page(struct page *page)
{
    static unsigned long resume;    // 恢复打印的时间点
    static unsigned long nr_shown;  // 已显示的报告次数
    static unsigned long nr_unshown; // 被抑制（未显示）的报告次数

    /* Don't complain about poisoned pages */
    // 不对被毒化的页（PageHWPoison）抱怨
    if (PageHWPoison(page)) {
        reset_page_mapcount(page); /* remove PageBuddy */ // 移除 PageBuddy 标志
        return;
    }

    /*
     * Allow a burst of 60 reports, then keep quiet for that minute;
     * or allow a steady drip of one report per second.
     */
    // 速率限制：允许突发 60 次报告，然后保持一分钟安静；或保持每秒一次的稳定速率。
    if (nr_shown == 60) {
        if (time_before(jiffies, resume)) { // 如果在一分钟静默期内
            nr_unshown++;                  // 抑制报告并计数
            goto out;
        }
        if (nr_unshown) { // 静默期结束，如果有被抑制的报告，则打印总数
            printk(KERN_ALERT
                   "BUG: Bad page state: %lu messages suppressed\n",
                 nr_unshown);
            nr_unshown = 0;
        }
        nr_shown = 0; // 重置已显示的计数
    }
    if (nr_shown++ == 0) // 如果是新的一轮报告，设置一分钟后的恢复时间
        resume = jiffies + 60 * HZ;

    // 打印坏页信息
    printk(KERN_ALERT "BUG: Bad page state in process %s  pfn:%05lx\n",
        current->comm, page_to_pfn(page));
    dump_page(page); // 打印页的详细信息

    print_modules(); // 打印模块列表
    dump_stack();    // 打印调用栈
out:
    /* Leave bad fields for debug, except PageBuddy could make trouble */
    reset_page_mapcount(page); /* remove PageBuddy */ // 移除 PageBuddy 标志，避免对 buddy system 造成进一步破坏
    add_taint(TAINT_BAD_PAGE); // 标记内核为被污染（Page Allocator 错误）
}
/*
 * Higher-order pages are called "compound pages".  They are structured thusly:
 *
 * The first PAGE_SIZE page is called the "head page".
 *
 * The remaining PAGE_SIZE pages are called "tail pages".
 *
 * All pages have PG_compound set.  All tail pages have their ->first_page
 * pointing at the head page.
 *
 * The first tail page's ->lru.next holds the address of the compound page's
 * put_page() function.  Its ->lru.prev holds the order of allocation.
 * This usage means that zero-order pages may not be compound.
 */

// 复合页（Compound Pages）的结构说明：
// 复合页指的是多个连续页组成的更大内存块（阶数 order > 0）。
// 1. 第一个 PAGE_SIZE 大小的页称为“**头页 (head page)**”。
// 2. 剩下的页称为“**尾页 (tail pages)**”。
// 3. 所有的页（头页和尾页）都设置了 **PG_compound** 标志。
// 4. 所有的尾页的 `->first_page` 字段都指向头页。
// 5. 第一个尾页的 `->lru.next` 字段被重用，存储了复合页的 `put_page()` 析构函数地址。
// 6. 第一个尾页的 `->lru.prev` 字段被重用，存储了复合页分配时的阶数 (order)。
//    注意：这意味着零阶 (order 0) 的页不能是复合页，因为它们没有尾页来存储这些信息。

// 释放复合页时调用的析构函数。
static void free_compound_page(struct page *page)
{
    // 调用底层的页面释放函数，并传入复合页的阶数。
    __free_pages_ok(page, compound_order(page));
}

// 准备一个复合页：设置头部和尾部标志，设置元数据。
void prep_compound_page(struct page *page, unsigned long order)
{
    int i;
    int nr_pages = 1 << order; // 页的总数量

    // 设置复合页的析构函数（释放函数）
    set_compound_page_dtor(page, free_compound_page);
    // 设置复合页的阶数（存储在第一个尾页的 lru.prev 中）
    set_compound_order(page, order);
    // 设置头页的 PageHead 标志
    __SetPageHead(page);
    // 遍历所有尾页
    for (i = 1; i < nr_pages; i++) {
        struct page *p = page + i;
        // 设置尾页的 PageTail 标志
        __SetPageTail(p);
        // 将尾页的页引用计数设置为 0 (确保它是空闲的)
        set_page_count(p, 0);
        // 设置尾页指向头页
        p->first_page = page;
    }
}

/* update __split_huge_page_refcount if you change this function */
// 销毁复合页，将其恢复为独立的普通页。
static int destroy_compound_page(struct page *page, unsigned long order)
{
    int i;
    int nr_pages = 1 << order;
    int bad = 0; // 错误计数器

    // 检查头页的有效性：阶数是否匹配，PageHead 标志是否设置
    if (unlikely(compound_order(page) != order) ||
        unlikely(!PageHead(page))) {
        bad_page(page); // 报告坏页
        bad++;
    }

    // 清除头页的 PageHead 标志
    __ClearPageHead(page);

    // 遍历所有尾页并清除其标志
    for (i = 1; i < nr_pages; i++) {
        struct page *p = page + i;

        // 检查尾页的有效性：PageTail 标志是否设置，first_page 是否指向正确的头页
        if (unlikely(!PageTail(p) || (p->first_page != page))) {
            bad_page(page); // 报告坏页
            bad++;
        }
        // 清除尾页的 PageTail 标志
        __ClearPageTail(p);
    }

    return bad; // 返回错误计数
}

// 准备零页：将分配到的页块内容清零
static inline void prep_zero_page(struct page *page, int order, gfp_t gfp_flags)
{
    int i;

    /*
     * clear_highpage() will use KM_USER0, so it's a bug to use __GFP_ZERO
     * and __GFP_HIGHMEM from hard or soft interrupt context.
     */
    // 如果在中断上下文中使用了 __GFP_HIGHMEM (高端内存) 或 __GFP_ZERO，则报告错误。
    // 因为 clear_highpage 需要映射高端页，这在中断上下文中是非法的。
    VM_BUG_ON((gfp_flags & __GFP_HIGHMEM) && in_interrupt());

    // 遍历页块中的所有页并清零其内容
    for (i = 0; i < (1 << order); i++)
        clear_highpage(page + i);
}

#ifdef CONFIG_DEBUG_PAGEALLOC
// 调试用的最小阶数，用于设置守卫页 (Guard Page)
unsigned int _debug_guardpage_minorder;

// 内核参数处理函数：设置 debug_guardpage_minorder
static int __init debug_guardpage_minorder_setup(char *buf)
{
    unsigned long res;

    // 将参数字符串转换为无符号长整型
    if (kstrtoul(buf, 10, &res) < 0 ||  res > MAX_ORDER / 2) {
        printk(KERN_ERR "Bad debug_guardpage_minorder value\n");
        return 0;
    }
    _debug_guardpage_minorder = res;
    printk(KERN_INFO "Setting debug_guardpage_minorder to %lu\n", res);
    return 0;
}
__setup("debug_guardpage_minorder=", debug_guardpage_minorder_setup);

// 设置页的守卫标志
static inline void set_page_guard_flag(struct page *page)
{
    __set_bit(PAGE_DEBUG_FLAG_GUARD, &page->debug_flags);
}

// 清除页的守卫标志
static inline void clear_page_guard_flag(struct page *page)
{
    __clear_bit(PAGE_DEBUG_FLAG_GUARD, &page->debug_flags);
}
#else
// 如果未定义 CONFIG_DEBUG_PAGEALLOC，这些函数为空操作 (inline static)
static inline void set_page_guard_flag(struct page *page) { }
static inline void clear_page_guard_flag(struct page *page) { }
#endif

// 设置页的阶数，并设置 PageBuddy 标志，表示该页是伙伴系统中的一个空闲块的头部
static inline void set_page_order(struct page *page, int order)
{
    set_page_private(page, order); // 将 order 存入 page_private 字段
    __SetPageBuddy(page);          // 设置 PageBuddy 标志
}

// 移除页的阶数信息和 PageBuddy 标志
static inline void rmv_page_order(struct page *page)
{
    __ClearPageBuddy(page); // 清除 PageBuddy 标志
    set_page_private(page, 0);      // 清除 page_private 字段
}

/*
 * Locate the struct page for both the matching buddy in our
 * pair (buddy1) and the combined O(n+1) page they form (page).
 *
 * 1) Any buddy B1 will have an order O twin B2 which satisfies
 * the following equation:
 *     B2 = B1 ^ (1 << O)
 * For example, if the starting buddy (buddy2) is #8 its order
 * 1 buddy is #10:
 *     B2 = 8 ^ (1 << 1) = 8 ^ 2 = 10
 *
 * 2) Any buddy B will have an order O+1 parent P which
 * satisfies the following equation:
 *     P = B & ~(1 << O)
 *
 * Assumption: *_mem_map is contiguous at least up to MAX_ORDER
 */
// 根据页的索引和阶数，找出其伙伴（buddy）的索引。
// 伙伴索引 = page_idx XOR (1 << order)
static inline unsigned long
__find_buddy_index(unsigned long page_idx, unsigned int order)
{
    return page_idx ^ (1 << order);
}

/*
 * This function checks whether a page is free && is the buddy
 * we can do coalesce a page and its buddy if
 * (a) the buddy is not in a hole &&
 * (b) the buddy is in the buddy system &&
 * (c) a page and its buddy have the same order &&
 * (d) a page and its buddy are in the same zone.
 *
 * For recording whether a page is in the buddy system, we set ->_mapcount -2.
 * Setting, clearing, and testing _mapcount -2 is serialized by zone->lock.
 *
 * For recording page's order, we use page_private(page).
 */
// 检查给定的页 (buddy) 是否满足成为页 (page) 伙伴的条件，以便进行合并。
static inline int page_is_buddy(struct page *page, struct page *buddy,
                                 int order)
{
    // (a) 检查 buddy 的 PFN 是否有效（即不在内存空洞中）
    if (!pfn_valid_within(page_to_pfn(buddy)))
        return 0;

    // (d) 检查页和伙伴是否在同一个区域 (Zone)
    if (page_zone_id(page) != page_zone_id(buddy))
        return 0;

    // (b) 检查 buddy 是否是 DEBUG_PAGEALLOC 守卫页，且阶数匹配
    if (page_is_guard(buddy) && page_order(buddy) == order) {
        // 守卫页的引用计数必须为 0
        VM_BUG_ON(page_count(buddy) != 0);
        return 1;
    }

    // (b) 检查 buddy 是否是伙伴系统中的空闲页 (PageBuddy 标志)，且 (c) 阶数匹配
    if (PageBuddy(buddy) && page_order(buddy) == order) {
        // 空闲页的引用计数必须为 0
        VM_BUG_ON(page_count(buddy) != 0);
        return 1;
    }
    return 0;
}

/*
 * Freeing function for a buddy system allocator.
 *
 * The concept of a buddy system is to maintain direct-mapped table
 * (containing bit values) for memory blocks of various "orders".
 * The bottom level table contains the map for the smallest allocatable
 * units of memory (here, pages), and each level above it describes
 * pairs of units from the levels below, hence, "buddies".
 * At a high level, all that happens here is marking the table entry
 * at the bottom level available, and propagating the changes upward
 * as necessary, plus some accounting needed to play nicely with other
 * parts of the VM system.
 * At each level, we keep a list of pages, which are heads of continuous
 * free pages of length of (1 << order) and marked with _mapcount -2. Page's
 * order is recorded in page_private(page) field.
 * So when we are allocating or freeing one, we can derive the state of the
 * other.  That is, if we allocate a small block, and both were   
 * free, the remainder of the region must be split into blocks.   
 * If a block is freed, and its buddy is also free, then this
 * triggers coalescing into a block of larger size.            
 *
 * -- wli
 */

// 伙伴系统释放一个页块的核心函数。
static inline void __free_one_page(struct page *page,
         struct zone *zone, unsigned int order,
         int migratetype) // 迁移类型 (可移动性)
{
    unsigned long page_idx;
    unsigned long combined_idx;
    unsigned long uninitialized_var(buddy_idx); // 伙伴页的索引
    struct page *buddy;                         // 伙伴页的 struct page

    // 1. 如果是复合页，则先销毁其复合结构。
    if (unlikely(PageCompound(page)))
        if (unlikely(destroy_compound_page(page, order)))
            return; // 销毁失败（如页面状态不一致），直接返回

    VM_BUG_ON(migratetype == -1); // 迁移类型不应为 -1

    // 计算页的相对索引（相对于该内存区或 MAX_ORDER 范围）
    page_idx = page_to_pfn(page) & ((1 << MAX_ORDER) - 1);

    // 检查页的索引是否与阶数对齐
    VM_BUG_ON(page_idx & ((1 << order) - 1));
    // 检查页是否在区域的正确范围内（仅在 CONFIG_DEBUG_VM 下生效）
    VM_BUG_ON(bad_range(zone, page));

    // 2. 向上合并 (Coalescing) 循环
    while (order < MAX_ORDER-1) {
        // 找到伙伴页的索引
        buddy_idx = __find_buddy_index(page_idx, order);
        // 计算伙伴页的 struct page 地址
        buddy = page + (buddy_idx - page_idx);

        // 检查伙伴页是否满足合并条件 (空闲，同阶，同区等)
        if (!page_is_buddy(page, buddy, order))
            break; // 伙伴不可用，停止合并

        /*
         * Our buddy is free or it is CONFIG_DEBUG_PAGEALLOC guard page,
         * merge with it and move up one order.
         */
        // 伙伴是空闲页（或调试守卫页），进行合并
        if (page_is_guard(buddy)) {
            // 如果是守卫页，清除守卫标志，更新页状态
            clear_page_guard_flag(buddy);
            set_page_private(page, 0);
            // 增加空闲页计数（守卫页不计入 free_area[]，但需要更新 NR_FREE_PAGES）
            __mod_zone_page_state(zone, NR_FREE_PAGES, 1 << order);
        } else {
            // 伙伴是正常的空闲页，从空闲列表中删除
            list_del(&buddy->lru);
            // 减少对应阶数的空闲块数量
            zone->free_area[order].nr_free--;
            // 移除伙伴页的阶数信息和 PageBuddy 标志
            rmv_page_order(buddy);
        }

        // 确定合并后新的页块的起始索引（即 page 和 buddy 中较小的那个索引）
        combined_idx = buddy_idx & page_idx;
        // 更新页指针为新合并的页块的头部
        page = page + (combined_idx - page_idx);
        // 更新页索引
        page_idx = combined_idx;
        // 阶数增加
        order++;
    }

    // 3. 将最终的页块标记为新阶数的空闲块头部
    set_page_order(page, order);

    /*
     * If this is not the largest possible page, check if the buddy
     * of the next-highest order is free. If it is, it's possible
     * that pages are being freed that will coalesce soon. In case,
     * that is happening, add the free page to the tail of the list
     * so it's less likely to be used soon and more likely to be merged
     * as a higher order page
     */
    // 4. 优化：延迟合并（将页块添加到空闲列表的尾部）
    // 如果当前阶数不是最大（MAX_ORDER-1），并且下一个更高阶数的伙伴也是空闲的...
    if ((order < MAX_ORDER-2) && pfn_valid_within(page_to_pfn(buddy))) {
        struct page *higher_page, *higher_buddy;
        // 计算更高阶页块的索引和地址
        combined_idx = buddy_idx & page_idx;
        higher_page = page + (combined_idx - page_idx);
        // 找到更高阶页块的伙伴索引
        buddy_idx = __find_buddy_index(combined_idx, order + 1);
        higher_buddy = higher_page + (buddy_idx - combined_idx);

        // 如果下一个更高阶的伙伴是空闲的 (page_is_buddy)，说明很快可能会进行高阶合并
        if (page_is_buddy(higher_page, higher_buddy, order + 1)) {
            // 将当前页块添加到空闲列表的尾部
            // 这样做是希望它能存活更久，直到其伙伴也被释放，然后进行更高阶的合并。
            list_add_tail(&page->lru,
                &zone->free_area[order].free_list[migratetype]);
            goto out;
        }
    }

    // 5. 将页块添加到空闲列表的头部（默认行为）
    list_add(&page->lru, &zone->free_area[order].free_list[migratetype]);
out:
    // 6. 更新空闲块总数
    zone->free_area[order].nr_free++;
}
/*
 * free_page_mlock() -- clean up attempts to free and mlocked() page.
 * Page should not be on lru, so no need to fix that up.
 * free_pages_check() will verify...
 */
// free_page_mlock()：处理被 mlocked() 锁定的页面释放时的清理工作。
// 页面在释放时应该已经不在 LRU 列表中。
static inline void free_page_mlock(struct page *page)
{
    // 减少区域的 NR_MLOCK 计数（被 mlocked 锁定的页数）
    __dec_zone_page_state(page, NR_MLOCK);
    // 统计 VM 事件：被 mlocked 锁定后又被释放的页数
    __count_vm_event(UNEVICTABLE_MLOCKFREED);
}

// free_pages_check()：释放页面前的基本一致性检查。
// 检查页面的关键状态（如引用计数、映射计数、标志）是否符合释放条件。
static inline int free_pages_check(struct page *page)
{
    // 如果以下任何条件为真，则页面状态错误，不能释放：
    if (unlikely(page_mapcount(page) |                 // 页被映射（mapcount > 0）
         (page->mapping != NULL)  |                 // 页有映射（例如，作为文件页或匿名页）
         (atomic_read(&page->_count) != 0) |        // 引用计数不为 0
         (page->flags & PAGE_FLAGS_CHECK_AT_FREE) | // 包含释放时需要检查的标志
         (mem_cgroup_bad_page_check(page)))) {      // memcg 检查认为页面状态不良
        bad_page(page); // 报告坏页
        return 1;
    }
    // 如果设置了 PAGE_FLAGS_CHECK_AT_PREP 标志，则在释放时清除它
    if (page->flags & PAGE_FLAGS_CHECK_AT_PREP)
        page->flags &= ~PAGE_FLAGS_CHECK_AT_PREP;
    return 0;
}

/*
 * Frees a number of pages from the PCP lists
 * Assumes all pages on list are in same zone, and of same order.
 * count is the number of pages to free.
 *
 * If the zone was previously in an "all pages pinned" state then look to
 * see if this freeing clears that state.
 *
 * And clear the zone's pages_scanned counter, to hold off the "all pages are
 * pinned" detection logic.
 */
// free_pcppages_bulk()：批量释放 Per-CPU 页列表 (PCP) 中的页。
static void free_pcppages_bulk(struct zone *zone, int count,
                     struct per_cpu_pages *pcp)
{
    int migratetype = 0; // 当前遍历的迁移类型
    int batch_free = 0;  // 本轮批量释放的页数
    int to_free = count; // 还需要释放的总页数

    // 锁定区域，并清除 "all pages pinned" 状态相关的标志
    spin_lock(&zone->lock);
    zone->all_unreclaimable = 0; // 假设区域不再是完全不可回收
    zone->pages_scanned = 0;     // 清除扫描计数，用于抑制“所有页都被钉住”的检测逻辑

    while (to_free) {
        struct page *page;
        struct list_head *list;

        /*
         * Remove pages from lists in a round-robin fashion. A
         * batch_free count is maintained that is incremented when an
         * empty list is encountered.  This is so more pages are freed
         * off fuller lists instead of spinning excessively around empty
         * lists
         */
        // 1. 循环找到下一个非空的 PCP 列表（以循环轮询方式）
        do {
            batch_free++;
            // 循环遍历 MIGRATE_PCPTYPES 迁移类型 (0, 1, 2)
            if (++migratetype == MIGRATE_PCPTYPES)
                migratetype = 0;
            list = &pcp->lists[migratetype];
        } while (list_empty(list));

        /* This is the only non-empty list. Free them all. */
        // 如果所有列表都被遍历了一遍，只找到一个非空的，则释放这个列表中的所有页
        if (batch_free == MIGRATE_PCPTYPES)
            batch_free = to_free;

        // 2. 从当前非空的列表中释放页
        do {
            // 获取列表中的最后一个页 (LIFO 策略，从尾部取出)
            page = list_entry(list->prev, struct page, lru);
            /* must delete as __free_one_page list manipulates */
            // 从 PCP 列表中删除，因为 __free_one_page 会操作页的 lru 字段
            list_del(&page->lru);
            /* MIGRATE_MOVABLE list may include MIGRATE_RESERVEs */
            // 释放单个页（阶数为 0，迁移类型从 page_private 中获取，因为 PCP 列表中只保存 0 阶页）
            __free_one_page(page, zone, 0, page_private(page));
            // 追踪事件：PCP 页已排出
            trace_mm_page_pcpu_drain(page, 0, page_private(page));
        } while (--to_free && --batch_free && !list_empty(list));
    }
    // 3. 更新区域的 NR_FREE_PAGES 计数
    __mod_zone_page_state(zone, NR_FREE_PAGES, count);
    spin_unlock(&zone->lock);
}

// free_one_page()：释放单个页块，并更新区域统计信息。
static void free_one_page(struct zone *zone, struct page *page, int order,
                 int migratetype)
{
    spin_lock(&zone->lock);
    // 清除 "all pages pinned" 状态相关的标志
    zone->all_unreclaimable = 0;
    zone->pages_scanned = 0;

    // 调用伙伴系统的核心释放和合并逻辑
    __free_one_page(page, zone, order, migratetype);
    // 更新区域的 NR_FREE_PAGES 计数
    __mod_zone_page_state(zone, NR_FREE_PAGES, 1 << order);
    spin_unlock(&zone->lock);
}

// free_pages_prepare()：页面释放前的准备工作（追踪、检查、清除元数据）。
static bool free_pages_prepare(struct page *page, unsigned int order)
{
    int i;
    int bad = 0;

    trace_mm_page_free(page, order);  // 追踪页面释放事件
    kmemcheck_free_shadow(page, order); // 供 kmemcheck 使用

    // 如果是匿名页，清除 mapping
    if (PageAnon(page))
        page->mapping = NULL;
    // 对页块中的所有页进行一致性检查
    for (i = 0; i < (1 << order); i++)
        bad += free_pages_check(page + i);
    if (bad)
        return false; // 检查失败，返回

    // 如果不是高端内存，则检查释放的内存区域上是否有未释放的锁或调试对象
    if (!PageHighMem(page)) {
        debug_check_no_locks_freed(page_address(page),PAGE_SIZE<<order);
        debug_check_no_obj_freed(page_address(page),
                        PAGE_SIZE << order);
    }
    // 体系结构相关的释放操作
    arch_free_page(page, order);
    // 销毁内核映射 (如果存在)
    kernel_map_pages(page, 1 << order, 0);

    return true;
}

// __free_pages_ok()：释放页块的入口点（已进行一些检查）。
static void __free_pages_ok(struct page *page, unsigned int order)
{
    unsigned long flags;
    // 检查并清除 Mlocked 标志
    int wasMlocked = __TestClearPageMlocked(page);

    // 执行释放前的准备工作和一致性检查
    if (!free_pages_prepare(page, order))
        return; // 准备失败（状态检查不通过），直接返回

    // 禁用本地中断，以保护区域锁
    local_irq_save(flags);
    if (unlikely(wasMlocked))
        free_page_mlock(page); // 如果曾被 Mlocked，进行清理
    // 统计 PGFREE 事件
    __count_vm_events(PGFREE, 1 << order);
    // 执行实际的伙伴系统释放和合并
    free_one_page(page_zone(page), page, order,
                     get_pageblock_migratetype(page)); // 获取页块的迁移类型
    local_irq_restore(flags); // 恢复本地中断
}

// __free_pages_bootmem()：专门用于引导内存 (bootmem) 阶段释放页面的函数。
void __meminit __free_pages_bootmem(struct page *page, unsigned int order)
{
    unsigned int nr_pages = 1 << order;
    unsigned int loop;

    // 预取页信息以优化性能
    prefetchw(page);
    for (loop = 0; loop < nr_pages; loop++) {
        struct page *p = &page[loop];

        if (loop + 1 < nr_pages)
            prefetchw(p + 1);
        // 清除 PageReserved 标志
        __ClearPageReserved(p);
        // 清除页引用计数
        set_page_count(p, 0);
    }

    // 设置引用计数为 1，表示页面现在可被内核使用
    set_page_refcounted(page);
    // 调用正常的页面释放函数，使其进入伙伴系统
    __free_pages(page, order);
}


/*
 * The order of subdivision here is critical for the IO subsystem.
 * Please do not alter this order without good reasons and regression
 * testing. Specifically, as large blocks of memory are subdivided,
 * the order in which smaller blocks are delivered depends on the order
 * they're subdivided in this function. This is the primary factor
 * influencing the order in which pages are delivered to the IO
 * subsystem according to empirical testing, and this is also justified
 * by considering the behavior of a buddy system containing a single
 * large block of memory acted on by a series of small allocations.
 * This behavior is a critical factor in sglist merging's success.
 *
 * -- wli
 */
// expand()：将一个高阶页块分割（分裂）成低阶页块，并将分裂出的页块添加到空闲列表。
static inline void expand(struct zone *zone, struct page *page,
     int low, int high, struct free_area *area,
     int migratetype)
{
    unsigned long size = 1 << high; // 当前页块大小（页数）

    // 从 high 阶（原始阶数）向下分裂到 low 阶（所需阶数）
    while (high > low) {
        area--;     // 移动到下一阶的 free_area 结构
        high--;     // 阶数降低
        size >>= 1; // 大小减半
        // 检查分裂出的页块是否在区域的正确范围内
        VM_BUG_ON(bad_range(zone, &page[size]));

#ifdef CONFIG_DEBUG_PAGEALLOC
        if (high < debug_guardpage_minorder()) {
            /*
             * Mark as guard pages (or page), that will allow to
             * merge back to allocator when buddy will be freed.
             * Corresponding page table entries will not be touched,
             * pages will stay not present in virtual address space
             */
            // 如果阶数低于守卫页最小阶数，则将其标记为守卫页 (Guard Page)
            INIT_LIST_HEAD(&page[size].lru);        // 初始化 LRU 列表头（不添加到列表中）
            set_page_guard_flag(&page[size]);       // 设置守卫页标志
            set_page_private(&page[size], high);   // 保存阶数
            /* Guard pages are not available for any usage */
            // 从区域空闲页总数中减去守卫页的大小
            __mod_zone_page_state(zone, NR_FREE_PAGES, -(1 << high));
            continue; // 跳过添加到空闲列表的步骤
        }
#endif
        // 将分裂出的页块（page[size]，即伙伴）添加到空闲列表
        list_add(&page[size].lru, &area->free_list[migratetype]);
        area->nr_free++;                  // 增加空闲块数量
        set_page_order(&page[size], high); // 设置页块的阶数和 PageBuddy 标志
    }
}

/*
 * This page is about to be returned from the page allocator
 */
// check_new_page()：分配页块后返回前的一致性检查。
// 检查页面的关键状态是否为零（干净）。
static inline int check_new_page(struct page *page)
{
    // 如果以下任何条件为真，则页面状态错误：
    if (unlikely(page_mapcount(page) |                 // 页被映射（mapcount > 0）
         (page->mapping != NULL)  |                 // 页有映射
         (atomic_read(&page->_count) != 0)  |       // 引用计数不为 0
         (page->flags & PAGE_FLAGS_CHECK_AT_PREP) | // 包含分配时需要检查的标志
         (mem_cgroup_bad_page_check(page)))) {      // memcg 检查认为页面状态不良
        bad_page(page);
        return 1;
    }
    return 0;
}

// prep_new_page()：准备新分配的页块（检查、设置元数据、清零、复合页设置）。
static int prep_new_page(struct page *page, int order, gfp_t gfp_flags)
{
    int i;

    // 对页块中的所有页进行一致性检查
    for (i = 0; i < (1 << order); i++) {
        struct page *p = page + i;
        if (unlikely(check_new_page(p)))
            return 1; // 检查失败
    }

    set_page_private(page, 0);  // 清除 private 字段
    set_page_refcounted(page);  // 设置引用计数为 1

    // 体系结构相关的分配操作
    arch_alloc_page(page, order);
    // 创建内核映射 (如果需要)
    kernel_map_pages(page, 1 << order, 1);

    // 如果设置了 __GFP_ZERO 标志，则将页块内容清零
    if (gfp_flags & __GFP_ZERO)
        prep_zero_page(page, order, gfp_flags);

    // 如果阶数大于 0 且设置了 __GFP_COMP 标志，则设置为复合页
    if (order && (gfp_flags & __GFP_COMP))
        prep_compound_page(page, order);

    return 0;
}

/*
 * Go through the free lists for the given migratetype and remove
 * the smallest available page from the freelists
 */
// __rmqueue_smallest()：从给定区域和迁移类型的空闲列表中移除所需阶数的最小页块。
static inline
struct page *__rmqueue_smallest(struct zone *zone, unsigned int order,
                         int migratetype)
{
    unsigned int current_order;
    struct free_area * area;
    struct page *page;

    /* Find a page of the appropriate size in the preferred list */
    // 1. 从所需阶数 (order) 开始，向上遍历所有更高阶数的空闲列表
    for (current_order = order; current_order < MAX_ORDER; ++current_order) {
        area = &(zone->free_area[current_order]);
        // 检查当前阶数的列表是否为空
        if (list_empty(&area->free_list[migratetype]))
            continue;

        // 2. 找到并移除页块
        page = list_entry(area->free_list[migratetype].next,
                             struct page, lru);
        list_del(&page->lru);         // 从空闲列表移除
        rmv_page_order(page);        // 移除伙伴系统相关标志
        area->nr_free--;             // 减少空闲块计数

        // 3. 将页块分裂到所需的阶数
        expand(zone, page, order, current_order, area, migratetype);
        return page; // 返回所需阶数的页块
    }

    return NULL; // 未找到空闲页块
}


/*
 * This array describes the order lists are fallen back to when
 * the free lists for the desirable migrate type are depleted
 */
// fallbacks：当首选的迁移类型（如 MIGRATE_UNMOVABLE）的空闲列表耗尽时，
// 后备（fallback）到哪个迁移类型的列表进行分配。
static int fallbacks[MIGRATE_TYPES][MIGRATE_TYPES-1] = {
    // [首选类型] = { 后备1, 后备2, 后备3 (保留页) }
    [MIGRATE_UNMOVABLE]   = { MIGRATE_RECLAIMABLE, MIGRATE_MOVABLE,   MIGRATE_RESERVE },
    [MIGRATE_RECLAIMABLE] = { MIGRATE_UNMOVABLE,   MIGRATE_MOVABLE,   MIGRATE_RESERVE },
    [MIGRATE_MOVABLE]     = { MIGRATE_RECLAIMABLE, MIGRATE_UNMOVABLE, MIGRATE_RESERVE },
    [MIGRATE_RESERVE]     = { MIGRATE_RESERVE,     MIGRATE_RESERVE,   MIGRATE_RESERVE }, /* Never used */
};

/*
 * Move the free pages in a range to the free lists of the requested type.
 * Note that start_page and end_pages are not aligned on a pageblock
 * boundary. If alignment is required, use move_freepages_block()
 */
// move_freepages()：将一个范围内的空闲页块（不一定对齐到 PageBlock）移动到新的迁移类型的空闲列表。
static int move_freepages(struct zone *zone,
               struct page *start_page, struct page *end_page,
               int migratetype)
{
    struct page *page;
    unsigned long order;
    int pages_moved = 0;

#ifndef CONFIG_HOLES_IN_ZONE
    /*
     * page_zone is not safe to call in this context when
     * CONFIG_HOLES_IN_ZONE is set. This bug check is probably redundant
     * anyway as we check zone boundaries in move_freepages_block().
     * Remove at a later date when no bug reports exist related to
     * grouping pages by mobility
     */
    // BUG_ON 检查：在没有内存空洞配置下，确保起始页和结束页属于同一个区域
    BUG_ON(page_zone(start_page) != page_zone(end_page));
#endif

    for (page = start_page; page <= end_page;) {
        /* Make sure we are not inadvertently changing nodes */
        // 确保页块仍然在同一个 NUMA 节点内
        VM_BUG_ON(page_to_nid(page) != zone_to_nid(zone));

        // 1. 跳过无效的 PFN（内存空洞）
        if (!pfn_valid_within(page_to_pfn(page))) {
            page++;
            continue;
        }

        // 2. 只处理 PageBuddy 标志已设置的页（即空闲页块的头部）
        if (!PageBuddy(page)) {
            page++;
            continue;
        }

        // 3. 移动页块
        order = page_order(page);
        // 将页块从其旧的空闲列表移动到新的迁移类型的空闲列表
        list_move(&page->lru,
               &zone->free_area[order].free_list[migratetype]);
        
        // 移动到下一个页块的头部
        page += 1 << order;
        pages_moved += 1 << order;
    }

    return pages_moved;
}

// move_freepages_block()：将一个 PageBlock 边界对齐的内存块中的所有空闲页块移动到新的迁移类型。
static int move_freepages_block(struct zone *zone, struct page *page,
                 int migratetype)
{
    unsigned long start_pfn, end_pfn;
    struct page *start_page, *end_page;

    // 1. 计算 PageBlock 对齐的起始 PFN
    start_pfn = page_to_pfn(page);
    start_pfn = start_pfn & ~(pageblock_nr_pages-1);
    start_page = pfn_to_page(start_pfn);
    
    // 计算 PageBlock 对齐的结束 PFN
    end_pfn = start_pfn + pageblock_nr_pages - 1;
    end_page = start_page + pageblock_nr_pages - 1;

    // 2. 边界检查：确保不越过区域（Zone）边界
    if (start_pfn < zone->zone_start_pfn)
        start_page = page; // PageBlock 跨越区域起始，从给定页开始
    
    // 如果 PageBlock 跨越区域结束，则不移动任何页（或仅移动 PageBlock 对齐前的部分，但这里简化为 0）
    if (end_pfn >= zone->zone_start_pfn + zone->spanned_pages)
        return 0;

    // 3. 调用 move_freepages 实际移动空闲页块
    return move_freepages(zone, start_page, end_page, migratetype);
}

// change_pageblock_range()：更改一个范围内的 PageBlock 的迁移类型。
// 用于设置一块内存区域（通常是高阶页块）中的 PageBlock 属性。
static void change_pageblock_range(struct page *pageblock_page,
                     int start_order, int migratetype)
{
    // 计算需要更改的 PageBlock 数量
    int nr_pageblocks = 1 << (start_order - pageblock_order);

    while (nr_pageblocks--) {
        // 设置当前 PageBlock 的迁移类型
        set_pageblock_migratetype(pageblock_page, migratetype);
        // 移动到下一个 PageBlock 的头部
        pageblock_page += pageblock_nr_pages;
    }
}
/* Remove an element from the buddy allocator from the fallback list */
// 尝试从伙伴分配器的回退（fallback）列表中移除一个页（或页块）
static inline struct page *
__rmqueue_fallback(struct zone *zone, int order, int start_migratetype)
{
	struct free_area * area;
	int current_order;
	struct page *page;
	int migratetype, i;

	/* Find the largest possible block of pages in the other list */
	// 从最大的页块（MAX_ORDER-1）开始，向下遍历到所需的页块大小 (order)
	for (current_order = MAX_ORDER-1; current_order >= order;
			--current_order) {
		// 遍历回退列表中定义的迁移类型（fallbacks[start_migratetype]）
		for (i = 0; i < MIGRATE_TYPES - 1; i++) {
			migratetype = fallbacks[start_migratetype][i];

			/* MIGRATE_RESERVE handled later if necessary */
			// MIGRATE_RESERVE 类型的页块留待后续处理，暂时跳过
			if (migratetype == MIGRATE_RESERVE)
				continue;

			// 获取当前 order 和 migratetype 对应的 free_area 结构
			area = &(zone->free_area[current_order]);
			// 检查对应的空闲列表是否为空
			if (list_empty(&area->free_list[migratetype]))
				continue;

			// 从链表头部取出第一个页块
			page = list_entry(area->free_list[migratetype].next,
					struct page, lru);
			// 减少该 order 链表中空闲页块的数量
			area->nr_free--;

			/*
			 * If breaking a large block of pages, move all free
			 * pages to the preferred allocation list. If falling
			 * back for a reclaimable kernel allocation, be more
			 * aggressive about taking ownership of free pages
			 */
			// 如果是分割一个大页块，或者请求的迁移类型是 MIGRATE_RECLAIMABLE，
			// 或者禁用按移动性分组（page_group_by_mobility_disabled），则尝试重新分配页块的迁移类型。
			if (unlikely(current_order >= (pageblock_order >> 1)) ||
					start_migratetype == MIGRATE_RECLAIMABLE ||
					page_group_by_mobility_disabled) {
				unsigned long pages;
				// 将页块内所有空闲页移动到 start_migratetype 对应的空闲列表中
				pages = move_freepages_block(zone, page,
							start_migratetype);

				/* Claim the whole block if over half of it is free */
				// 如果页块中空闲页的数量超过一半，或禁用分组，则将整个页块标记为 start_migratetype
				if (pages >= (1 << (pageblock_order-1)) ||
						page_group_by_mobility_disabled)
					set_pageblock_migratetype(page,
							start_migratetype);

				// 之后将从页块中取页，并将其视为 start_migratetype 类型
				migratetype = start_migratetype;
			}

			/* Remove the page from the freelists */
			// 将页从当前空闲链表中删除
			list_del(&page->lru);
			// 清除页的 order 信息
			rmv_page_order(page);

			/* Take ownership for orders >= pageblock_order */
			// 如果分配的 order 大于等于 pageblock_order (一个大页块的大小)
			if (current_order >= pageblock_order)
				// 更新页块范围的迁移类型为 start_migratetype
				change_pageblock_range(page, current_order,
							start_migratetype);

			// 分割页块：将 current_order 的页块分解为 order 大小的请求页块和剩余的页块，并将剩余页块放回空闲列表
			expand(zone, page, order, current_order, area, migratetype);

			// 记录内存分配的事件（用于追踪外部碎片）
			trace_mm_page_alloc_extfrag(page, order, current_order,
				start_migratetype, migratetype);

			return page;
		}
	}

	return NULL; // 未找到合适的页块
}

/*
 * Do the hard work of removing an element from the buddy allocator.
 * Call me with the zone->lock already held.
 */
// 执行从伙伴分配器中移除页块的主要工作。调用时 zone->lock 必须已经持有。
static struct page *__rmqueue(struct zone *zone, unsigned int order,
					int migratetype)
{
	struct page *page;

retry_reserve:
	// 1. 首先尝试从指定 order 和指定 migratetype 的最小匹配链表中分配页
	page = __rmqueue_smallest(zone, order, migratetype);

	// 如果失败，并且不是请求 MIGRATE_RESERVE 类型的页
	if (unlikely(!page) && migratetype != MIGRATE_RESERVE) {
		// 2. 尝试从回退列表中分配页（使用不同的迁移类型）
		page = __rmqueue_fallback(zone, order, migratetype);

		/*
		 * Use MIGRATE_RESERVE rather than fail an allocation. goto
		 * is used because __rmqueue_smallest is an inline function
		 * and we want just one call site
		 */
		// 如果回退列表分配也失败，则尝试使用 MIGRATE_RESERVE 类型分配页
		if (!page) {
			migratetype = MIGRATE_RESERVE;
			// 跳回 retry_reserve 再次尝试 __rmqueue_smallest，这次使用 MIGRATE_RESERVE
			goto retry_reserve;
		}
	}

	// 记录内存分配（区域锁已持有）的事件
	trace_mm_page_alloc_zone_locked(page, order, migratetype);
	return page;
}

/*
 * Obtain a specified number of elements from the buddy allocator, all under
 * a single hold of the lock, for efficiency.  Add them to the supplied list.
 * Returns the number of new pages which were placed at *list.
 */
// 批量从伙伴分配器获取指定数量（count）的页块，以提高效率（只需持锁一次）。
// 将获取的页块添加到提供的 list 链表中。返回实际获取的页块数量。
static int rmqueue_bulk(struct zone *zone, unsigned int order, 
			unsigned long count, struct list_head *list,
			int migratetype, int cold)
{
	int i;
	
	// 锁定区域
	spin_lock(&zone->lock);
	// 循环获取指定数量的页
	for (i = 0; i < count; ++i) {
		struct page *page = __rmqueue(zone, order, migratetype);
		if (unlikely(page == NULL))
			break; // 分配失败，退出

		/*
		 * Split buddy pages returned by expand() are received here
		 * in physical page order. The page is added to the callers and
		 * list and the list head then moves forward. From the callers
		 * perspective, the linked list is ordered by page number in
		 * some conditions. This is useful for IO devices that can
		 * merge IO requests if the physical pages are ordered
		 * properly.
		 */
		// 如果是“热”页 (cold == 0)，添加到列表头部；如果是“冷”页，添加到列表尾部。
		// 这对于某些 IO 设备要求物理页连续的场景很有用。
		if (likely(cold == 0))
			list_add(&page->lru, list);
		else
			list_add_tail(&page->lru, list);
		// 设置页的 private 字段为迁移类型（用于后续释放）
		set_page_private(page, migratetype);
		// 将 list 指针移动到刚添加的页的 lru 字段，以便下一次添加的页插在它后面，保持物理页号的顺序
		list = &page->lru;
	}
	// 更新区域的空闲页计数：减少 (i << order) 个 0 阶页
	__mod_zone_page_state(zone, NR_FREE_PAGES, -(i << order));
	// 解锁区域
	spin_unlock(&zone->lock);
	return i; // 返回实际分配的页块数量
}

#ifdef CONFIG_NUMA
/*
 * Called from the vmstat counter updater to drain pagesets of this
 * currently executing processor on remote nodes after they have
 * expired.
 *
 * Note that this function must be called with the thread pinned to
 * a single processor.
 */
// 消耗/清空（Drain）指定区域和指定 per-cpu 页集 (pcp) 中的页
void drain_zone_pages(struct zone *zone, struct per_cpu_pages *pcp)
{
	unsigned long flags;
	int to_drain;

	local_irq_save(flags); // 禁用本地中断
	// 确定要消耗/清空的页数：如果达到批量大小，就清空一个批量大小；否则清空所有当前页数
	if (pcp->count >= pcp->batch)
		to_drain = pcp->batch;
	else
		to_drain = pcp->count;
	// 批量释放 pcp 中的页到伙伴分配器
	free_pcppages_bulk(zone, to_drain, pcp);
	pcp->count -= to_drain; // 更新 pcp 中的页数
	local_irq_restore(flags); // 恢复本地中断
}
#endif

/*
 * Drain pages of the indicated processor.
 *
 * The processor must either be the current processor and the
 * thread pinned to the current processor or a processor that
 * is not online.
 */
// 消耗/清空（Drain）指定 CPU 的所有 zone 的 per-cpu 页集中的页
static void drain_pages(unsigned int cpu)
{
	unsigned long flags;
	struct zone *zone;

	// 遍历所有已填充的区域（zone）
	for_each_populated_zone(zone) {
		struct per_cpu_pageset *pset;
		struct per_cpu_pages *pcp;

		local_irq_save(flags); // 禁用本地中断
		// 获取指定 CPU 对应的 pageset
		pset = per_cpu_ptr(zone->pageset, cpu);

		pcp = &pset->pcp;
		// 如果 pcp 中有页
		if (pcp->count) {
			// 批量释放 pcp 中的所有页到伙伴分配器
			free_pcppages_bulk(zone, pcp->count, pcp);
			pcp->count = 0; // 清零计数
		}
		local_irq_restore(flags); // 恢复本地中断
	}
}

/*
 * Spill all of this CPU's per-cpu pages back into the buddy allocator.
 */
// 将当前 CPU 的所有 per-cpu 页集中的页返回给伙伴分配器
void drain_local_pages(void *arg)
{
	drain_pages(smp_processor_id()); // 调用 drain_pages 清空当前 CPU 的页
}

/*
 * Spill all the per-cpu pages from all CPUs back into the buddy allocator.
 *
 * Note that this code is protected against sending an IPI to an offline
 * CPU but does not guarantee sending an IPI to newly hotplugged CPUs:
 * on_each_cpu_mask() blocks hotplug and won't talk to offlined CPUs but
 * nothing keeps CPUs from showing up after we populated the cpumask and
 * before the call to on_each_cpu_mask().
 */
// 将所有 CPU 的 per-cpu 页集中的页返回给伙伴分配器（全系统清空）
void drain_all_pages(void)
{
	int cpu;
	struct per_cpu_pageset *pcp;
	struct zone *zone;

	/*
	 * Allocate in the BSS so we wont require allocation in
	 * direct reclaim path for CONFIG_CPUMASK_OFFSTACK=y
	 */
	// 静态分配一个 cpumask，用于记录有 pcp 页的 CPU
	static cpumask_t cpus_with_pcps;

	/*
	 * We don't care about racing with CPU hotplug event
	 * as offline notification will cause the notified
	 * cpu to drain that CPU pcps and on_each_cpu_mask
	 * disables preemption as part of its processing
	 */
	// 遍历所有在线的 CPU
	for_each_online_cpu(cpu) {
		bool has_pcps = false;
		// 遍历该 CPU 上所有已填充的 zone
		for_each_populated_zone(zone) {
			pcp = per_cpu_ptr(zone->pageset, cpu);
			// 检查 pcp 中是否有页
			if (pcp->pcp.count) {
				has_pcps = true;
				break;
			}
		}
		// 如果有页，则设置对应的 cpumask 位
		if (has_pcps)
			cpumask_set_cpu(cpu, &cpus_with_pcps);
		else
			cpumask_clear_cpu(cpu, &cpus_with_pcps);
	}
	// 对 cpumask 中所有 CPU 执行 drain_local_pages 函数
	on_each_cpu_mask(&cpus_with_pcps, drain_local_pages, NULL, 1);
}

#ifdef CONFIG_HIBERNATION
// 仅在 CONFIG_HIBERNATION 开启时编译

// 标记区域中的空闲页，用于休眠（Hibernation）
void mark_free_pages(struct zone *zone)
{
	unsigned long pfn, max_zone_pfn;
	unsigned long flags;
	int order, t;
	struct list_head *curr;

	// 如果区域没有跨越任何页（spanned_pages 为 0），则返回
	if (!zone->spanned_pages)
		return;

	spin_lock_irqsave(&zone->lock, flags); // 锁定区域并禁用中断

	// 遍历区域内的所有 PFN (Page Frame Number)
	max_zone_pfn = zone->zone_start_pfn + zone->spanned_pages;
	for (pfn = zone->zone_start_pfn; pfn < max_zone_pfn; pfn++)
		if (pfn_valid(pfn)) { // 检查 PFN 是否有效
			struct page *page = pfn_to_page(pfn);

			// 如果页未被休眠机制禁止使用（即不是特殊页），则取消标记其为“空闲”
			if (!swsusp_page_is_forbidden(page))
				swsusp_unset_page_free(page);
		}

	// 遍历所有 order 和 migratetype 的空闲列表
	for_each_migratetype_order(order, t) {
		// 遍历空闲列表中的每个页块
		list_for_each(curr, &zone->free_area[order].free_list[t]) {
			unsigned long i;

			// 获取页块的起始 PFN
			pfn = page_to_pfn(list_entry(curr, struct page, lru));
			// 标记页块中的所有页为“空闲”
			for (i = 0; i < (1UL << order); i++)
				swsusp_set_page_free(pfn_to_page(pfn + i));
		}
	}
	spin_unlock_irqrestore(&zone->lock, flags); // 恢复中断并解锁
}
#endif /* CONFIG_PM */

/*
 * Free a 0-order page
 * cold == 1 ? free a cold page : free a hot page
 */
// 释放一个 0 阶（单个）页。cold 参数指示是“热”页（0）还是“冷”页（1）。
// “热”页倾向于被添加到 per-cpu 列表的头部，以保持缓存局部性；“冷”页添加到尾部。
void free_hot_cold_page(struct page *page, int cold)
{
	struct zone *zone = page_zone(page); // 获取页所属的区域
	struct per_cpu_pages *pcp;
	unsigned long flags;
	int migratetype;
	// 检查并清除 Mlocked 标志，记录是否曾被锁定
	int wasMlocked = __TestClearPageMlocked(page);

	// 进行释放页前的准备工作（检查是否是 compound page，是否是尾页等）
	if (!free_pages_prepare(page, 0))
		return;

	// 获取页块的迁移类型
	migratetype = get_pageblock_migratetype(page);
	// 将迁移类型保存在页的 private 字段中
	set_page_private(page, migratetype);
	local_irq_save(flags); // 禁用本地中断
	
	// 如果页曾被 Mlocked，则调用 free_page_mlock 处理其锁定状态
	if (unlikely(wasMlocked))
		free_page_mlock(page);
	// 统计 PGFREE 事件
	__count_vm_event(PGFREE);

	/*
	 * We only track unmovable, reclaimable and movable on pcp lists.
	 * Free ISOLATE pages back to the allocator because they are being
	 * offlined but treat RESERVE as movable pages so we can get those
	 * areas back if necessary. Otherwise, we may have to free
	 * excessively into the page allocator
	 */
	// per-cpu 列表只跟踪 MIGRATE_UNMOVABLE, MIGRATE_RECLAIMABLE 和 MIGRATE_MOVABLE
	if (migratetype >= MIGRATE_PCPTYPES) {
		// 如果是 MIGRATE_ISOLATE（隔离页，通常用于内存下线），直接释放回伙伴分配器
		if (unlikely(migratetype == MIGRATE_ISOLATE)) {
			free_one_page(zone, page, 0, migratetype);
			goto out;
		}
		// 其他不被 pcp 跟踪的类型（如 MIGRATE_RESERVE）视为 MIGRATE_MOVABLE
		migratetype = MIGRATE_MOVABLE;
	}

	// 获取当前 CPU 对应的 per-cpu 页集
	pcp = &this_cpu_ptr(zone->pageset)->pcp;
	// 将页添加到 per-cpu 列表，cold=1 添加到尾部（冷），cold=0 添加到头部（热）
	if (cold)
		list_add_tail(&page->lru, &pcp->lists[migratetype]);
	else
		list_add(&page->lru, &pcp->lists[migratetype]);
	pcp->count++; // 增加 pcp 中的页计数
	
	// 如果页计数达到高水位线（high），则批量释放页到伙伴分配器
	if (pcp->count >= pcp->high) {
		free_pcppages_bulk(zone, pcp->batch, pcp);
		pcp->count -= pcp->batch; // 减少计数
	}

out:
	local_irq_restore(flags); // 恢复本地中断
}

/*
 * Free a list of 0-order pages
 */
// 释放一个 0 阶页的链表
void free_hot_cold_page_list(struct list_head *list, int cold)
{
	struct page *page, *next;

	// 遍历链表中的每个页（list_for_each_entry_safe 允许在循环中删除元素）
	list_for_each_entry_safe(page, next, list, lru) {
		trace_mm_page_free_batched(page, cold); // 记录批量释放页的事件
		// 释放单个页
		free_hot_cold_page(page, cold);
	}
}

/*
 * split_page takes a non-compound higher-order page, and splits it into
 * n (1<<order) sub-pages: page[0..n]
 * Each sub-page must be freed individually.
 *
 * Note: this is probably too low level an operation for use in drivers.
 * Please consult with lkml before using this in your driver.
 */
// 分割一个非复合页的高阶页块。将其分割成 (1 << order) 个 0 阶子页。
// 每个子页必须单独释放。
void split_page(struct page *page, unsigned int order)
{
	int i;

	// 运行时检查：确保页不是复合页，并且引用计数不为 0
	VM_BUG_ON(PageCompound(page));
	VM_BUG_ON(!page_count(page));

#ifdef CONFIG_KMEMCHECK
	/*
	 * Split shadow pages too, because free(page[0]) would
	 * otherwise free the whole shadow.
	 */
	// 如果启用 kmemcheck，也分割对应的影子页
	if (kmemcheck_page_is_tracked(page))
		split_page(virt_to_page(page[0].shadow), order);
#endif

	// 从第二个子页（索引 1）开始，设置其引用计数为 1（使其可以被单独释放）
	for (i = 1; i < (1 << order); i++)
		set_page_refcounted(page + i);
}
/*
 * Similar to split_page except the page is already free. As this is only
 * being used for migration, the migratetype of the block also changes.
 * As this is called with interrupts disabled, the caller is responsible
 * for calling arch_alloc_page() and kernel_map_page() after interrupts
 * are enabled.
 *
 * Note: this is probably too low level an operation for use in drivers.
 * Please consult with lkml before using this in your driver.
 */
// 分割一个已在空闲列表中的高阶页块。主要用于内存迁移。
int split_free_page(struct page *page)
{
	unsigned int order;
	unsigned long watermark;
	struct zone *zone;

	// 调试检查：确保页块确实在伙伴系统中（设置了 PageBuddy 标志）
	BUG_ON(!PageBuddy(page));

	zone = page_zone(page);
	// 获取页块的阶数
	order = page_order(page);

	/* Obey watermarks as if the page was being allocated */
	// 像分配页一样检查水位线。所需的最小空闲页数是低水位线 + 当前 order 的页数
	watermark = low_wmark_pages(zone) + (1 << order);
	// 如果区域的空闲页不足以满足低水位线检查，则不进行分割
	if (!zone_watermark_ok(zone, 0, watermark, 0, 0))
		return 0;

	/* Remove page from free list */
	// 从空闲列表中移除该页块
	list_del(&page->lru);
	// 减少对应 order 的空闲页块计数
	zone->free_area[order].nr_free--;
	// 移除页的 order 信息
	rmv_page_order(page);
	// 更新区域的总空闲页计数
	__mod_zone_page_state(zone, NR_FREE_PAGES, -(1UL << order));

	/* Split into individual pages */
	// 将基页（页块的起始页）设置为引用计数（因为现在它被视为单个页）
	set_page_refcounted(page);
	// 调用 split_page 来分割页块，并设置所有子页的引用计数
	split_page(page, order);

	// 如果页块大小大于等于 pageblock_order - 1（即页块级别或接近页块级别）
	if (order >= pageblock_order - 1) {
		struct page *endpage = page + (1 << order) - 1;
		// 遍历页块内的所有 pageblock 边界
		for (; page < endpage; page += pageblock_nr_pages)
			// 将这些 pageblock 的迁移类型设置为 MIGRATE_MOVABLE，因为该函数主要用于迁移
			set_pageblock_migratetype(page, MIGRATE_MOVABLE);
	}

	// 返回分割出的 0 阶页的数量
	return 1 << order;
}

/*
 * Really, prep_compound_page() should be called from __rmqueue_bulk(). 	But
 * we cheat by calling it from here, in the order > 0 path. 	Saves a branch
 * or two.
 */
// 从伙伴分配器或 per-cpu 页缓存（pcp）中获取页块的函数。
static inline
struct page *buffered_rmqueue(struct zone *preferred_zone,
			struct zone *zone, int order, gfp_t gfp_flags,
			int migratetype)
{
	unsigned long flags;
	struct page *page;
	// 检查是否请求 "冷" 页
	int cold = !!(gfp_flags & __GFP_COLD);

again:
	// 1. 处理 0 阶页分配 (使用 per-cpu 页缓存)
	if (likely(order == 0)) {
		struct per_cpu_pages *pcp;
		struct list_head *list;

		local_irq_save(flags); // 禁用本地中断
		// 获取当前 CPU 的 pcp
		pcp = &this_cpu_ptr(zone->pageset)->pcp;
		// 获取对应迁移类型的 pcp 列表
		list = &pcp->lists[migratetype];
		// 如果 pcp 列表为空
		if (list_empty(list)) {
			// 批量从伙伴分配器中获取页，填充到 pcp 列表
			pcp->count += rmqueue_bulk(zone, 0,
					pcp->batch, list,
					migratetype, cold);
			// 如果批量获取后列表仍为空，则分配失败
			if (unlikely(list_empty(list)))
				goto failed;
		}

		// 根据 cold 标志从列表的头部（热）或尾部（冷）取出页
		if (cold)
			page = list_entry(list->prev, struct page, lru); // 尾部
		else
			page = list_entry(list->next, struct page, lru); // 头部

		// 从 pcp 列表中移除页
		list_del(&page->lru);
		pcp->count--;
	} else {
		// 2. 处理 高阶页分配 (直接从伙伴分配器获取)
		if (unlikely(gfp_flags & __GFP_NOFAIL)) {
			/* ... __GFP_NOFAIL 警告信息 ... */
			// 警告：__GFP_NOFAIL 不应用于 order > 1 的分配
			WARN_ON_ONCE(order > 1);
		}
		spin_lock_irqsave(&zone->lock, flags); // 锁定区域
		// 从伙伴分配器中获取页块
		page = __rmqueue(zone, order, migratetype);
		spin_unlock(&zone->lock); // 解锁区域
		if (!page)
			goto failed; // 分配失败
		// 更新区域的总空闲页计数
		__mod_zone_page_state(zone, NR_FREE_PAGES, -(1 << order));
	}

	// 统计页分配事件
	__count_zone_vm_events(PGALLOC, zone, 1 << order);
	// 更新区域统计信息
	zone_statistics(preferred_zone, zone, gfp_flags);
	local_irq_restore(flags); // 恢复本地中断

	// 运行时检查：页是否在区域的有效范围内
	VM_BUG_ON(bad_range(zone, page));
	// 准备新分配的页 (如清除 Compound 标志, 调用 prep_compound_page 等)
	if (prep_new_page(page, order, gfp_flags))
		goto again; // 如果 prep_new_page 返回 true，通常意味着页块被分割或处理，需要重新尝试获取页
	return page;

failed:
	local_irq_restore(flags); // 恢复本地中断
	return NULL; // 返回 NULL 表示分配失败
}

/* The ALLOC_WMARK bits are used as an index to zone->watermark */
#define ALLOC_WMARK_MIN 	WMARK_MIN	// 最小水位线
#define ALLOC_WMARK_LOW 	WMARK_LOW	// 低水位线
#define ALLOC_WMARK_HIGH 	WMARK_HIGH	// 高水位线
#define ALLOC_NO_WATERMARKS 0x04 /* don't check watermarks at all */

/* Mask to get the watermark bits */
#define ALLOC_WMARK_MASK 	(ALLOC_NO_WATERMARKS-1) // 用于获取水位线索引的掩码

#define ALLOC_HARDER 		0x10 /* try to alloc harder */	// 尝试更困难地分配
#define ALLOC_HIGH 		0x20 /* __GFP_HIGH set */		// 设置了 __GFP_HIGH 标志（高优先级）
#define ALLOC_CPUSET 		0x40 /* check for correct cpuset */	// 检查 cpuset 限制

#ifdef CONFIG_FAIL_PAGE_ALLOC
// 以下代码块用于配置内核中的页分配失败注入功能 (Fault Injection)

static struct {
	struct fault_attr attr;

	u32 ignore_gfp_highmem;
	u32 ignore_gfp_wait;
	u32 min_order;
} fail_page_alloc = {
	.attr = FAULT_ATTR_INITIALIZER,
	.ignore_gfp_wait = 1,
	.ignore_gfp_highmem = 1,
	.min_order = 1,
};

static int __init setup_fail_page_alloc(char *str)
{
	return setup_fault_attr(&fail_page_alloc.attr, str);
}
__setup("fail_page_alloc=", setup_fail_page_alloc);

// 判断是否应该注入页分配失败
static int should_fail_alloc_page(gfp_t gfp_mask, unsigned int order)
{
	// 如果请求阶数小于最小失败阶数，不失败
	if (order < fail_page_alloc.min_order)
		return 0;
	// 如果设置了 __GFP_NOFAIL 标志，不失败
	if (gfp_mask & __GFP_NOFAIL)
		return 0;
	// 如果设置了 __GFP_HIGHMEM 且配置为忽略，不失败
	if (fail_page_alloc.ignore_gfp_highmem && (gfp_mask & __GFP_HIGHMEM))
		return 0;
	// 如果设置了 __GFP_WAIT 且配置为忽略，不失败
	if (fail_page_alloc.ignore_gfp_wait && (gfp_mask & __GFP_WAIT))
		return 0;

	// 根据故障注入属性判断是否应该失败
	return should_fail(&fail_page_alloc.attr, 1 << order);
}

#ifdef CONFIG_FAULT_INJECTION_DEBUG_FS
// ... DebugFS 相关代码 ...
#endif /* CONFIG_FAULT_INJECTION_DEBUG_FS */

#else /* CONFIG_FAIL_PAGE_ALLOC */

// 如果没有启用故障注入，则始终返回 0 (不失败)
static inline int should_fail_alloc_page(gfp_t gfp_mask, unsigned int order)
{
	return 0;
}

#endif /* CONFIG_FAIL_PAGE_ALLOC */

/*
 * Return true if free pages are above 'mark'. This takes into account the order
 * of the allocation.
 */
// 内部函数：检查区域的空闲页是否满足给定的水位线 (mark) 要求
static bool __zone_watermark_ok(struct zone *z, int order, unsigned long mark,
			int classzone_idx, int alloc_flags, long free_pages)
{
	/* free_pages my go negative - that's OK */
	long min = mark;
	int o;

	// 从总空闲页中减去一个 "order" 页块所需的大致页数，以便在分配后仍能保持水位线
	free_pages -= (1 << order) - 1;
	
	// 根据分配标志降低实际所需的最小空闲页数 (min)
	if (alloc_flags & ALLOC_HIGH)
		min -= min / 2; // __GFP_HIGH: 需求更低 (减少 1/2)
	if (alloc_flags & ALLOC_HARDER)
		min -= min / 4; // ALLOC_HARDER: 需求更低 (减少 1/4)

	// 检查当前剩余空闲页数是否大于等于 (min + 低内存保留页)
	if (free_pages <= min + z->lowmem_reserve[classzone_idx])
		return false; // 不满足水位线

	// 对比总空闲页数 vs. 水位线，同时考虑到碎片化（fragmentation）的影响
	for (o = 0; o < order; o++) {
		/* At the next order, this order's pages become unavailable */
		// 减去所有低于当前阶数 'order' 的空闲页数量（因为它们不能用于满足 'order' 阶的请求）
		free_pages -= z->free_area[o].nr_free << o;

		/* Require fewer higher order pages to be free */
		// 随着阶数增加，对空闲页数量的要求也相应减少
		min >>= 1;

		// 如果当前剩余页数低于调整后的水位线，则不满足
		if (free_pages <= min)
			return false;
	}
	return true; // 满足水位线
}

// 外部函数：检查区域的水位线，使用当前区域的空闲页计数
bool zone_watermark_ok(struct zone *z, int order, unsigned long mark,
			int classzone_idx, int alloc_flags)
{
	return __zone_watermark_ok(z, order, mark, classzone_idx, alloc_flags,
					zone_page_state(z, NR_FREE_PAGES));
}

// 外部函数：安全检查区域的水位线，考虑 per-cpu 计数器的漂移
bool zone_watermark_ok_safe(struct zone *z, int order, unsigned long mark,
			int classzone_idx, int alloc_flags)
{
	// 获取空闲页计数（可能包含 per-cpu 计数器的漂移）
	long free_pages = zone_page_state(z, NR_FREE_PAGES);

	// 如果空闲页低于漂移标记 (percpu_drift_mark)，则获取一个“快照”计数（将 per-cpu 计数器中的页也考虑在内）
	if (z->percpu_drift_mark && free_pages < z->percpu_drift_mark)
		free_pages = zone_page_state_snapshot(z, NR_FREE_PAGES);

	// 使用更精确（或更保守）的空闲页计数进行水位线检查
	return __zone_watermark_ok(z, order, mark, classzone_idx, alloc_flags,
							free_pages);
}

#ifdef CONFIG_NUMA
/*
 * zlc_setup - Setup for "zonelist cache". 	Uses cached zone data to
 * skip over zones that are not allowed by the cpuset, or that have
 * been recently (in last second) found to be nearly full. 	See further
 * comments in mmzone.h. 	Reduces cache footprint of zonelist scans
 * that have to skip over a lot of full or unallowed zones.
 *
 * If the zonelist cache is present in the passed in zonelist, then
 * returns a pointer to the allowed node mask (either the current
 * tasks mems_allowed, or node_states[N_HIGH_MEMORY].)
 *
 * If the zonelist cache is not available for this zonelist, does
 * nothing and returns NULL.
 *
 * If the fullzones BITMAP in the zonelist cache is stale (more than
 * a second since last zap'd) then we zap it out (clear its bits.)
 *
 * We hold off even calling zlc_setup, until after we've checked the
 * first zone in the zonelist, on the theory that most allocations will
 * be satisfied from that first zone, so best to examine that zone as
 * quickly as we can.
 */
// 设置 zonelist cache (区域列表缓存)，用于加速 NUMA 节点上的内存分配。
static nodemask_t *zlc_setup(struct zonelist *zonelist, int alloc_flags)
{
	struct zonelist_cache *zlc; /* cached zonelist speedup info */
	nodemask_t *allowednodes; 	/* zonelist_cache approximation */

	// 获取 zonelist_cache
	zlc = zonelist->zlcache_ptr;
	if (!zlc)
		return NULL; // 如果没有缓存，则返回 NULL

	// 检查 fullzones 位图是否过期 (超过 HZ - 1 秒)
	if (time_after(jiffies, zlc->last_full_zap + HZ)) {
		// 如果过期，清空 fullzones 位图
		bitmap_zero(zlc->fullzones, MAX_ZONES_PER_ZONELIST);
		zlc->last_full_zap = jiffies; // 更新清空时间
	}

	// 确定允许的节点掩码 (allowednodes)
	allowednodes = !in_interrupt() && (alloc_flags & ALLOC_CPUSET) ?
					 &cpuset_current_mems_allowed : // 如果在进程上下文且需要检查 cpuset，则使用当前进程的 mems_allowed
					 &node_states[N_HIGH_MEMORY];	 // 否则使用所有有高内存的节点
	return allowednodes;
}
/*
 * Given 'z' scanning a zonelist, run a couple of quick checks to see
 * if it is worth looking at further for free memory:
 * 1) Check that the zone isn't thought to be full (doesn't have its
 * bit set in the zonelist_cache fullzones BITMAP).
 * 2) Check that the zones node (obtained from the zonelist_cache
 * z_to_n[] mapping) is allowed in the passed in allowednodes mask.
 * Return true (non-zero) if zone is worth looking at further, or
 * else return false (zero) if it is not.
 *
 * This check -ignores- the distinction between various watermarks,
 * such as GFP_HIGH, GFP_ATOMIC, PF_MEMALLOC, ... 	If a zone is
 * found to be full for any variation of these watermarks, it will
 * be considered full for up to one second by all requests, unless
 * we are so low on memory on all allowed nodes that we are forced
 * into the second scan of the zonelist.
 *
 * In the second scan we ignore this zonelist cache and exactly
 * apply the watermarks to all zones, even it is slower to do so.
 * We are low on memory in the second scan, and should leave no stone
 * unturned looking for a free page.
 */
// 检查给定的区域（zone）是否值得尝试分配，使用了 zonelist cache (zlc) 加速。
static int zlc_zone_worth_trying(struct zonelist *zonelist, struct zoneref *z,
				nodemask_t *allowednodes)
{
	struct zonelist_cache *zlc; /* cached zonelist speedup info */
	int i; 					/* index of *z in zonelist zones */
	int n; 					/* node that zone *z is on */

	zlc = zonelist->zlcache_ptr;
	if (!zlc)
		return 1; // 如果没有缓存，则始终值得尝试

	// 计算当前 zoneref 在 zonelist->_zonerefs 数组中的索引 i
	i = z - zonelist->_zonerefs;
	// 通过索引 i 从缓存中获取区域所属的 NUMA 节点号 n
	n = zlc->z_to_n[i];

	/* This zone is worth trying if it is allowed but not full */
	// 满足两个条件才值得尝试：
	// 1. 区域所在的节点 n 包含在允许的节点掩码 allowednodes 中。
	// 2. 区域 i 在 fullzones 位图中没有设置（即不被认为已满）。
	return node_isset(n, *allowednodes) && !test_bit(i, zlc->fullzones);
}

/*
 * Given 'z' scanning a zonelist, set the corresponding bit in
 * zlc->fullzones, so that subsequent attempts to allocate a page
 * from that zone don't waste time re-examining it.
 */
// 标记 zonelist cache 中对应的区域为“已满”。
static void zlc_mark_zone_full(struct zonelist *zonelist, struct zoneref *z)
{
	struct zonelist_cache *zlc; /* cached zonelist speedup info */
	int i; 					/* index of *z in zonelist zones */

	zlc = zonelist->zlcache_ptr;
	if (!zlc)
		return;

	// 计算 zoneref 的索引 i
	i = z - zonelist->_zonerefs;

	// 设置 fullzones 位图中的对应位，表示该区域已满
	set_bit(i, zlc->fullzones);
}

/*
 * clear all zones full, called after direct reclaim makes progress so that
 * a zone that was recently full is not skipped over for up to a second
 */
// 清除 zonelist cache 中所有区域的“已满”标记。
static void zlc_clear_zones_full(struct zonelist *zonelist)
{
	struct zonelist_cache *zlc; /* cached zonelist speedup info */

	zlc = zonelist->zlcache_ptr;
	if (!zlc)
		return;

	// 清空 fullzones 位图
	bitmap_zero(zlc->fullzones, MAX_ZONES_PER_ZONELIST);
}

#else 	/* CONFIG_NUMA */

// 当 CONFIG_NUMA 未启用时的存根（stub）函数。
static nodemask_t *zlc_setup(struct zonelist *zonelist, int alloc_flags)
{
	return NULL;
}

static int zlc_zone_worth_trying(struct zonelist *zonelist, struct zoneref *z,
				nodemask_t *allowednodes)
{
	return 1; // 始终返回值得尝试
}

static void zlc_mark_zone_full(struct zonelist *zonelist, struct zoneref *z)
{
}

static void zlc_clear_zones_full(struct zonelist *zonelist)
{
}
#endif 	/* CONFIG_NUMA */

/*
 * get_page_from_freelist goes through the zonelist trying to allocate
 * a page.
 */
// 遍历区域列表（zonelist），尝试分配一个页。
static struct page *
get_page_from_freelist(gfp_t gfp_mask, nodemask_t *nodemask, unsigned int order,
		struct zonelist *zonelist, int high_zoneidx, int alloc_flags,
		struct zone *preferred_zone, int migratetype)
{
	struct zoneref *z;
	struct page *page = NULL;
	int classzone_idx;
	struct zone *zone;
	nodemask_t *allowednodes = NULL;/* zonelist_cache approximation */
	int zlc_active = 0; 			/* set if using zonelist_cache */
	int did_zlc_setup = 0; 			/* just call zlc_setup() one time */

	// 获取首选区域的索引，用于水位线检查中的低内存保留页计算
	classzone_idx = zone_idx(preferred_zone);
zonelist_scan:
	/*
	 * Scan zonelist, looking for a zone with enough free.
	 * See also cpuset_zone_allowed() comment in kernel/cpuset.c.
	 */
	// 遍历区域列表中的所有区域
	for_each_zone_zonelist_nodemask(zone, z, zonelist,
						high_zoneidx, nodemask) {
		// NUMA 优化：如果 zlc 处于激活状态，并且区域被 zlc 标记为不值得尝试（已满或不允许），则跳过
		if (NUMA_BUILD && zlc_active &&
			!zlc_zone_worth_trying(zonelist, z, allowednodes))
				continue;
		
		// 检查 cpuset 限制（如果设置了 ALLOC_CPUSET 标志）
		if ((alloc_flags & ALLOC_CPUSET) &&
			!cpuset_zone_allowed_softwall(zone, gfp_mask))
				continue;
		
		/*
		 * When allocating a page cache page for writing, we
		 * want to get it from a zone that is within its dirty
		 * limit, such that no single zone holds more than its
		 * proportional share of globally allowed dirty pages.
		 * ... (关于脏页限制的注释)
		 */
		// 如果请求是写操作 (__GFP_WRITE) 且分配标志是 ALLOC_WMARK_LOW (低水位线)
		if ((alloc_flags & ALLOC_WMARK_LOW) &&
			(gfp_mask & __GFP_WRITE) && !zone_dirty_ok(zone))
			// 如果区域的脏页数量超出其限制，则该区域视为已满
			goto this_zone_full;

		BUILD_BUG_ON(ALLOC_NO_WATERMARKS < NR_WMARK);
		// 检查水位线
		if (!(alloc_flags & ALLOC_NO_WATERMARKS)) {
			unsigned long mark;
			int ret;

			// 获取当前水位线的值 (MIN/LOW/HIGH)
			mark = zone->watermark[alloc_flags & ALLOC_WMARK_MASK];
			// 检查区域的空闲页是否满足水位线要求
			if (zone_watermark_ok(zone, order, mark,
						classzone_idx, alloc_flags))
				goto try_this_zone; // 满足要求，尝试分配

			// 如果是 NUMA 系统，且这是第一次尝试 zlc_setup
			if (NUMA_BUILD && !did_zlc_setup && nr_online_nodes > 1) {
				/*
				 * we do zlc_setup if there are multiple nodes
				 * and before considering the first zone allowed
				 * by the cpuset.
				 */
				// 设置 zlc，获取允许的节点掩码
				allowednodes = zlc_setup(zonelist, alloc_flags);
				zlc_active = 1;
				did_zlc_setup = 1;
			}

			// 如果 zone_reclaim_mode 为 0 (禁用区域回收)，则区域视为已满
			if (zone_reclaim_mode == 0)
				goto this_zone_full;

			/*
			 * As we may have just activated ZLC, check if the first
			 * eligible zone has failed zone_reclaim recently.
			 */
			// 重新检查 zlc，避免对刚设置 zlc 后发现已满的区域进行回收
			if (NUMA_BUILD && zlc_active &&
				!zlc_zone_worth_trying(zonelist, z, allowednodes))
				continue;

			// 尝试区域回收 (zone reclaim)
			ret = zone_reclaim(zone, gfp_mask, order);
			switch (ret) {
			case ZONE_RECLAIM_NOSCAN:
				/* did not scan */
				continue; // 未进行回收，继续下一个区域
			case ZONE_RECLAIM_FULL:
				/* scanned but unreclaimable */
				continue; // 已回收但仍不足，继续下一个区域
			default:
				/* did we reclaim enough */
				// 回收后，再次检查水位线是否满足
				if (!zone_watermark_ok(zone, order, mark,
							classzone_idx, alloc_flags))
					goto this_zone_full; // 仍不足，区域视为已满
			}
		}

try_this_zone:
		// 尝试从该区域的空闲列表中分配页
		page = buffered_rmqueue(preferred_zone, zone, order,
						gfp_mask, migratetype);
		if (page)
			break; // 分配成功，退出循环

this_zone_full:
		// 如果是 NUMA 系统，且分配失败，则将该区域标记为“已满”，用于 zlc 加速
		if (NUMA_BUILD)
			zlc_mark_zone_full(zonelist, z);
	}

	// 第一次扫描结束，如果 NUMA 启用且分配失败，并且 zlc 曾激活
	if (unlikely(NUMA_BUILD && page == NULL && zlc_active)) {
		/* Disable zlc cache for second zonelist scan */
		// 禁用 zlc 缓存，进行第二次完整的 zonelist 扫描
		zlc_active = 0;
		goto zonelist_scan;
	}
	return page; // 返回分配到的页（可能为 NULL）
}
/*
 * Large machines with many possible nodes should not always dump per-node
 * meminfo in irq context.
 */
// 检查是否应该抑制打印内存信息 (show_mem)，特别是在中断上下文中运行于拥有大量节点的机器上。
static inline bool should_suppress_show_mem(void)
{
	bool ret = false;

#if NODES_SHIFT > 8
	// 如果节点数量的位移量大于 8 (即节点数 > 256)，并且当前在中断上下文
	ret = in_interrupt(); // 则返回 true，抑制打印
#endif
	return ret;
}

static DEFINE_RATELIMIT_STATE(nopage_rs,
		DEFAULT_RATELIMIT_INTERVAL,
		DEFAULT_RATELIMIT_BURST); // 定义一个用于限制“页分配失败”警告频率的状态机

// 打印页分配失败的警告信息
void warn_alloc_failed(gfp_t gfp_mask, int order, const char *fmt, ...)
{
	// 默认的过滤标志：抑制打印 per-node 的内存信息 (SHOW_MEM_FILTER_NODES)
	unsigned int filter = SHOW_MEM_FILTER_NODES;

	// 如果设置了 __GFP_NOWARN (不警告)，或者未通过速率限制，或者调试保护页最小阶数大于 0 (通常在调试时抑制警告)
	if ((gfp_mask & __GFP_NOWARN) || !__ratelimit(&nopage_rs) ||
		debug_guardpage_minorder() > 0)
		return;

	/*
	 * Walking all memory to count page types is very expensive and should
	 * be inhibited in non-blockable contexts.
	 */
	// 如果不是可阻塞的分配 (__GFP_WAIT 未设置)，则抑制打印所有页的计数 (因为它很慢)
	if (!(gfp_mask & __GFP_WAIT))
		filter |= SHOW_MEM_FILTER_PAGE_COUNT;

	/*
	 * This documents exceptions given to allocations in certain
	 * contexts that are allowed to allocate outside current's set
	 * of allowed nodes.
	 */
	// 如果不是禁止使用内存保留区的分配 (__GFP_NOMEMALLOC 未设置)
	if (!(gfp_mask & __GFP_NOMEMALLOC))
		// 如果是 OOM killer 进程 (TIF_MEMDIE) 或内存分配路径 (PF_MEMALLOC) 或进程退出 (PF_EXITING)
		if (test_thread_flag(TIF_MEMDIE) ||
			(current->flags & (PF_MEMALLOC | PF_EXITING)))
			// 允许分配超出当前任务的节点集，因此清除抑制 per-node 信息的标志
			filter &= ~SHOW_MEM_FILTER_NODES;

	// 如果在中断上下文或不是可阻塞的分配
	if (in_interrupt() || !(gfp_mask & __GFP_WAIT))
		// 同样清除抑制 per-node 信息的标志，因为此时页分配的节点限制被放宽
		filter &= ~SHOW_MEM_FILTER_NODES;

	if (fmt) {
		struct va_format vaf;
		va_list args;

		va_start(args, fmt);

		vaf.fmt = fmt;
		vaf.va = &args;

		pr_warn("%pV", &vaf); // 打印自定义的警告信息

		va_end(args);
	}

	// 打印标准的页分配失败信息
	pr_warn("%s: page allocation failure: order:%d, mode:0x%x\n",
		current->comm, order, gfp_mask);

	dump_stack(); // 打印调用栈
	
	// 如果不应抑制，则打印内存统计信息
	if (!should_suppress_show_mem())
		show_mem(filter);
}

// 判断是否应该重试页分配
static inline int
should_alloc_retry(gfp_t gfp_mask, unsigned int order,
				unsigned long did_some_progress,
				unsigned long pages_reclaimed)
{
	/* Do not loop if specifically requested */
	if (gfp_mask & __GFP_NORETRY)
		return 0; // 如果设置了 __GFP_NORETRY，不重试

	/* Always retry if specifically requested */
	if (gfp_mask & __GFP_NOFAIL)
		return 1; // 如果设置了 __GFP_NOFAIL，始终重试

	/*
	 * Suspend converts GFP_KERNEL to __GFP_WAIT which can prevent reclaim
	 * making forward progress without invoking OOM. Suspend also disables
	 * storage devices so kswapd will not help. Bail if we are suspending.
	 */
	// 如果没有取得任何进展 (did_some_progress 为 0)，且系统处于挂起存储 (suspend) 状态，则不重试
	if (!did_some_progress && pm_suspended_storage())
		return 0;

	/*
	 * In this implementation, order <= PAGE_ALLOC_COSTLY_ORDER
	 * means __GFP_NOFAIL, but that may not be true in other
	 * implementations.
	 */
	// 对于小于等于 PAGE_ALLOC_COSTLY_ORDER (通常是 3) 的分配，总是重试 (视为低阶关键分配)
	if (order <= PAGE_ALLOC_COSTLY_ORDER)
		return 1;

	/*
	 * For order > PAGE_ALLOC_COSTLY_ORDER, if __GFP_REPEAT is
	 * specified, then we retry until we no longer reclaim any pages
	 * (above), or we've reclaimed an order of pages at least as
	 * large as the allocation's order. In both cases, if the
	 * allocation still fails, we stop retrying.
	 */
	// 对于高阶分配，如果设置了 __GFP_REPEAT，且回收的页数仍少于请求的页数，则重试
	if (gfp_mask & __GFP_REPEAT && pages_reclaimed < (1 << order))
		return 1;

	return 0; // 默认不重试
}

// 尝试分配页，如果失败，可能会触发 OOM killer
static inline struct page *
__alloc_pages_may_oom(gfp_t gfp_mask, unsigned int order,
	struct zonelist *zonelist, enum zone_type high_zoneidx,
	nodemask_t *nodemask, struct zone *preferred_zone,
	int migratetype)
{
	struct page *page;

	/* Acquire the OOM killer lock for the zones in zonelist */
	// 尝试获取 zonelist 的 OOM killer 锁。如果失败 (另一个进程正在处理 OOM)，则等待 1 jiffy 后返回 NULL
	if (!try_set_zonelist_oom(zonelist, gfp_mask)) {
		schedule_timeout_uninterruptible(1);
		return NULL;
	}

	/*
	 * PM-freezer should be notified that there might be an OOM killer on
	 * its way to kill and wake somebody up. This is too early and we might
	 * end up not killing anything but false positives are acceptable.
	 * See freeze_processes.
	 */
	note_oom_kill(); // 通知 OOM killer 即将运行

	/*
	 * Go through the zonelist yet one more time, keep very high watermark
	 * here, this is only to catch a parallel oom killing, we must fail if
	 * we're still under heavy pressure.
	 */
	// 最后一次尝试分配页，使用高水位线 (ALLOC_WMARK_HIGH) 和 __GFP_HARDWALL 标志 (忽略 cpuset 限制)
	page = get_page_from_freelist(gfp_mask|__GFP_HARDWALL, nodemask,
		order, zonelist, high_zoneidx,
		ALLOC_WMARK_HIGH|ALLOC_CPUSET,
		preferred_zone, migratetype);
	if (page)
		goto out; // 分配成功，退出

	// 如果不是 __GFP_NOFAIL 请求，检查是否满足 OOM killer 的触发条件
	if (!(gfp_mask & __GFP_NOFAIL)) {
		/* The OOM killer will not help higher order allocs */
		if (order > PAGE_ALLOC_COSTLY_ORDER)
			goto out; // 高阶分配不触发 OOM killer
		/* The OOM killer does not needlessly kill tasks for lowmem */
		if (high_zoneidx < ZONE_NORMAL)
			goto out; // 低于 ZONE_NORMAL 的区域分配失败 (如 ZONE_DMA) 不触发 OOM killer
		/*
		 * GFP_THISNODE contains __GFP_NORETRY and we never hit this.
		 * Sanity check for bare calls of __GFP_THISNODE, not real OOM.
		 * The caller should handle page allocation failure by itself if
		 * it specifies __GFP_THISNODE.
		 * Note: Hugepage uses it but will hit PAGE_ALLOC_COSTLY_ORDER.
		 */
		if (gfp_mask & __GFP_THISNODE)
			goto out; // __GFP_THISNODE 也不触发 OOM killer
	}
	/* Exhausted what can be done so it's blamo time */
	// 触发 OOM killer
	out_of_memory(zonelist, gfp_mask, order, nodemask, false);

out:
	// 释放 OOM killer 锁
	clear_zonelist_oom(zonelist, gfp_mask);
	return page;
}

#ifdef CONFIG_COMPACTION
/* Try memory compaction for high-order allocations before reclaim */
// 在直接回收之前，尝试进行内存规整 (memory compaction) 以满足高阶分配
static struct page *
__alloc_pages_direct_compact(gfp_t gfp_mask, unsigned int order,
	struct zonelist *zonelist, enum zone_type high_zoneidx,
	nodemask_t *nodemask, int alloc_flags, struct zone *preferred_zone,
	int migratetype, bool sync_migration,
	bool *deferred_compaction,
	unsigned long *did_some_progress)
{
	struct page *page;

	if (!order)
		return NULL; // 0 阶分配不需要规整

	// 如果规整被延迟 (上次规整失败)，则直接返回
	if (compaction_deferred(preferred_zone, order)) {
		*deferred_compaction = true;
		return NULL;
	}

	current->flags |= PF_MEMALLOC; // 标记进程处于内存分配路径 (防止死锁)
	// 尝试规整页，did_some_progress 记录规整是否进行
	*did_some_progress = try_to_compact_pages(zonelist, order, gfp_mask,
						nodemask, sync_migration);
	current->flags &= ~PF_MEMALLOC;

	if (*did_some_progress != COMPACT_SKIPPED) { // 如果进行了规整
		/* Page migration frees to the PCP lists but we want merging */
		// 页迁移将页释放到 per-cpu 列表 (pcp)，为确保页块合并，清空当前 CPU 的 pcp 列表
		drain_pages(get_cpu());
		put_cpu();

		// 规整后尝试分配页
		page = get_page_from_freelist(gfp_mask, nodemask,
				order, zonelist, high_zoneidx,
				alloc_flags, preferred_zone,
				migratetype);
		if (page) {
			// 规整成功，清除延迟和失败记录
			preferred_zone->compact_considered = 0;
			preferred_zone->compact_defer_shift = 0;
			// 如果当前 order 大于历史失败 order，则更新失败 order
			if (order >= preferred_zone->compact_order_failed)
				preferred_zone->compact_order_failed = order + 1;
			count_vm_event(COMPACTSUCCESS); // 统计成功事件
			return page;
		}

		/*
		 * It's bad if compaction run occurs and fails.
		 * The most likely reason is that pages exist,
		 * but not enough to satisfy watermarks.
		 */
		count_vm_event(COMPACTFAIL); // 统计失败事件

		/*
		 * As async compaction considers a subset of pageblocks, only
		 * defer if the failure was a sync compaction failure.
		 */
		// 如果是同步规整失败，则延迟后续的规整尝试
		if (sync_migration)
			defer_compaction(preferred_zone, order);

		cond_resched(); // 允许调度
	}

	return NULL;
}
#else
// 如果未启用 CONFIG_COMPACTION，则返回 NULL 的存根函数
static inline struct page *
__alloc_pages_direct_compact(gfp_t gfp_mask, unsigned int order,
	struct zonelist *zonelist, enum zone_type high_zoneidx,
	nodemask_t *nodemask, int alloc_flags, struct zone *preferred_zone,
	int migratetype, bool sync_migration,
	bool *deferred_compaction,
	unsigned long *did_some_progress)
{
	return NULL;
}
#endif /* CONFIG_COMPACTION */

/* The really slow allocator path where we enter direct reclaim */
// 慢速分配路径：执行直接回收 (Direct Reclaim)
static inline struct page *
__alloc_pages_direct_reclaim(gfp_t gfp_mask, unsigned int order,
	struct zonelist *zonelist, enum zone_type high_zoneidx,
	nodemask_t *nodemask, int alloc_flags, struct zone *preferred_zone,
	int migratetype, unsigned long *did_some_progress)
{
	struct page *page = NULL;
	struct reclaim_state reclaim_state;
	bool drained = false;

	cond_resched(); // 允许调度

	/* We now go into synchronous reclaim */
	cpuset_memory_pressure_bump(); // 增加 cpuset 内存压力计数
	current->flags |= PF_MEMALLOC; // 标记进程处于内存分配路径
	lockdep_set_current_reclaim_state(gfp_mask); // 设置锁依赖 (lockdep) 的回收状态
	reclaim_state.reclaimed_slab = 0;
	current->reclaim_state = &reclaim_state;

	// 尝试释放页 (进行同步回收)
	*did_some_progress = try_to_free_pages(zonelist, order, gfp_mask, nodemask);

	current->reclaim_state = NULL;
	lockdep_clear_current_reclaim_state();
	current->flags &= ~PF_MEMALLOC;

	cond_resched(); // 允许调度

	// 如果没有取得任何进展，返回 NULL
	if (unlikely(!(*did_some_progress)))
		return NULL;

	/* After successful reclaim, reconsider all zones for allocation */
	// 如果回收成功，清除 NUMA 的 zonelist cache (zlc)，以便重新考虑所有区域
	if (NUMA_BUILD)
		zlc_clear_zones_full(zonelist);

retry:
	// 回收后再次尝试分配页
	page = get_page_from_freelist(gfp_mask, nodemask, order,
						zonelist, high_zoneidx,
						alloc_flags, preferred_zone,
						migratetype);

	/*
	 * If an allocation failed after direct reclaim, it could be because
	 * pages are pinned on the per-cpu lists. Drain them and try again
	 */
	// 如果分配失败，且 pcp 列表未被清空 (drained 为 false)
	if (!page && !drained) {
		drain_all_pages(); // 清空所有 CPU 的 per-cpu 页缓存
		drained = true;
		goto retry; // 再次尝试分配
	}

	return page;
}
/*
 * This is called in the allocator slow-path if the allocation request is of
 * sufficient urgency to ignore watermarks and take other desperate measures
 */
static inline struct page *
__alloc_pages_high_priority(gfp_t gfp_mask, unsigned int order,
    struct zonelist *zonelist, enum zone_type high_zoneidx,
    nodemask_t *nodemask, struct zone *preferred_zone,
    int migratetype)
{
    struct page *page;

    do {
        // 尝试从空闲列表中获取页，使用 ALLOC_NO_WATERMARKS 标志，忽略水位线
        page = get_page_from_freelist(gfp_mask, nodemask, order,
            zonelist, high_zoneidx, ALLOC_NO_WATERMARKS,
            preferred_zone, migratetype);

        // 如果没有找到页，且设置了 __GFP_NOFAIL 标志（表示不允许失败）
        if (!page && gfp_mask & __GFP_NOFAIL)
            // 等待一段时间（如果系统拥塞的话），然后重试。HZ/50 大约是 20 毫秒
            wait_iff_congested(preferred_zone, BLK_RW_ASYNC, HZ/50);
    // 如果没有找到页 并且 设置了 __GFP_NOFAIL 标志，则继续循环尝试
    } while (!page && (gfp_mask & __GFP_NOFAIL));

    return page;
}

static inline
void wake_all_kswapd(unsigned int order, struct zonelist *zonelist,
                        enum zone_type high_zoneidx,
                        enum zone_type classzone_idx)
{
    struct zoneref *z;
    struct zone *zone;

    // 遍历 zonelist 中所有合适的区域
    for_each_zone_zonelist(zone, z, zonelist, high_zoneidx)
        // 唤醒 kswapd 进程，让它对该区域进行内存回收
        wakeup_kswapd(zone, order, classzone_idx);
}

static inline int
gfp_to_alloc_flags(gfp_t gfp_mask)
{
    // 默认分配标志：使用 MIN 水位线和 cpuset 限制
    int alloc_flags = ALLOC_WMARK_MIN | ALLOC_CPUSET;
    // 判断是否是原子操作（不应等待，也不应唤醒 kswapd）
    const bool atomic = !(gfp_mask & (__GFP_WAIT | __GFP_NO_KSWAPD));

    // 编译时检查，确保 __GFP_HIGH 和 ALLOC_HIGH 值一致，以节省运行时检查
    BUILD_BUG_ON(__GFP_HIGH != (__force gfp_t) ALLOC_HIGH);

    /*
     * The caller may dip into page reserves a bit more if the caller
     * cannot run direct reclaim, or if the caller has realtime scheduling
     * policy or is asking for __GFP_HIGH memory. GFP_ATOMIC requests will
     * set both ALLOC_HARDER (atomic == true) and ALLOC_HIGH (__GFP_HIGH).
     */
    // 将 __GFP_HIGH 标志（如果存在）转换为 alloc_flags
    alloc_flags |= (__force int) (gfp_mask & __GFP_HIGH);

    if (atomic) {
        /*
         * Not worth trying to allocate harder for __GFP_NOMEMALLOC even
         * if it can't schedule.
         */
        // 如果不是 __GFP_NOMEMALLOC（不使用内存分配器保留的内存），则尝试更努力地分配
        if (!(gfp_mask & __GFP_NOMEMALLOC))
            alloc_flags |= ALLOC_HARDER;
        /*
         * Ignore cpuset mems for GFP_ATOMIC rather than fail, see the
         * comment for __cpuset_node_allowed_softwall().
         */
        // GFP_ATOMIC 分配忽略 cpuset 限制
        alloc_flags &= ~ALLOC_CPUSET;
    } else if (unlikely(rt_task(current)) && !in_interrupt())
        // 如果不是原子操作，但当前任务是实时任务且不在中断中，则尝试更努力地分配
        alloc_flags |= ALLOC_HARDER;

    // 如果不是 __GFP_NOMEMALLOC
    if (likely(!(gfp_mask & __GFP_NOMEMALLOC))) {
        // 如果不在中断中，并且：
        // 1. 当前任务设置了 PF_MEMALLOC 标志（可以使用保留内存，例如 OOM killer）
        // 2. 或当前线程设置了 TIF_MEMDIE 标志（正在被 OOM killer 杀死）
        if (!in_interrupt() &&
            ((current->flags & PF_MEMALLOC) ||
             unlikely(test_thread_flag(TIF_MEMDIE))))
            // 则忽略水位线进行分配（ALLOC_NO_WATERMARKS）
            alloc_flags |= ALLOC_NO_WATERMARKS;
    }

    return alloc_flags;
}

static inline struct page *
__alloc_pages_slowpath(gfp_t gfp_mask, unsigned int order,
    struct zonelist *zonelist, enum zone_type high_zoneidx,
    nodemask_t *nodemask, struct zone *preferred_zone,
    int migratetype)
{
    // 检查是否允许等待
    const gfp_t wait = gfp_mask & __GFP_WAIT;
    struct page *page = NULL;
    int alloc_flags;
    unsigned long pages_reclaimed = 0; // 已回收的页数
    unsigned long did_some_progress;   // 本次操作是否取得了进展
    bool sync_migration = false;       // 是否进行同步页迁移
    bool deferred_compaction = false;  // 内存规整是否被延迟

    /*
     * In the slowpath, we sanity check order to avoid ever trying to
     * reclaim >= MAX_ORDER areas which will never succeed. Callers may
     * be using allocators in order of preference for an area that is
     * too large.
     */
    // 检查请求的 order 是否太大（大于或等于 MAX_ORDER）
    if (order >= MAX_ORDER) {
        // 如果没有设置 __GFP_NOWARN，则发出警告
        WARN_ON_ONCE(!(gfp_mask & __GFP_NOWARN));
        return NULL;
    }

    /*
     * GFP_THISNODE (meaning __GFP_THISNODE, __GFP_NORETRY and
     * __GFP_NOWARN set) should not cause reclaim since the subsystem
     * (f.e. slab) using GFP_THISNODE may choose to trigger reclaim
     * using a larger set of nodes after it has established that the
     * allowed per node queues are empty and that nodes are
     * over allocated.
     */
    // 如果是 NUMA 架构且设置了 GFP_THISNODE（仅限本节点，不重试，不警告），则不进行回收，直接失败
    if (NUMA_BUILD && (gfp_mask & GFP_THISNODE) == GFP_THISNODE)
        goto nopage;

restart:
    // 如果没有设置 __GFP_NO_KSWAPD 标志（允许唤醒 kswapd）
    if (!(gfp_mask & __GFP_NO_KSWAPD))
        // 唤醒所有 kswapd 进程进行内存回收
        wake_all_kswapd(order, zonelist, high_zoneidx,
                         zone_idx(preferred_zone));

    /*
     * OK, we're below the kswapd watermark and have kicked background
     * reclaim. Now things get more complex, so set up alloc_flags according
     * to how we want to proceed.
     */
    // 根据 gfp_mask 计算分配标志
    alloc_flags = gfp_to_alloc_flags(gfp_mask);

    /*
     * Find the true preferred zone if the allocation is unconstrained by
     * cpusets.
     */
    // 如果没有 cpuset 限制（ALLOC_CPUSET 未设置）且没有 nodemask，找到真正的首选区域
    if (!(alloc_flags & ALLOC_CPUSET) && !nodemask)
        first_zones_zonelist(zonelist, high_zoneidx, NULL,
                         &preferred_zone);

rebalance:
    /* This is the last chance, in general, before the goto nopage. */
    // 第二次尝试分配，这次使用 MIN 水位线
    page = get_page_from_freelist(gfp_mask, nodemask, order, zonelist,
                high_zoneidx, alloc_flags & ~ALLOC_NO_WATERMARKS,
                preferred_zone, migratetype);
    if (page)
        goto got_pg;

    /* Allocate without watermarks if the context allows */
    // 如果允许忽略水位线
    if (alloc_flags & ALLOC_NO_WATERMARKS) {
        // 调用高优先级分配函数（忽略水位线）
        page = __alloc_pages_high_priority(gfp_mask, order,
                        zonelist, high_zoneidx, nodemask,
                        preferred_zone, migratetype);
        if (page)
            goto got_pg;
    }

    /* Atomic allocations - we can't balance anything */
    // 如果是原子分配（不允许等待），则直接失败
    if (!wait)
        goto nopage;

    /* Avoid recursion of direct reclaim */
    // 如果当前任务已设置 PF_MEMALLOC 标志（通常表示已在进行内存回收），避免递归回收
    if (current->flags & PF_MEMALLOC)
        goto nopage;

    /* Avoid allocations with no watermarks from looping endlessly */
    // 如果正在被 OOM killer 杀死 (TIF_MEMDIE) 且不是 __GFP_NOFAIL，则避免无限循环，直接失败
    if (test_thread_flag(TIF_MEMDIE) && !(gfp_mask & __GFP_NOFAIL))
        goto nopage;

    /*
     * Try direct compaction. The first pass is asynchronous. Subsequent
     * attempts after direct reclaim are synchronous
     */
    // 尝试直接内存规整（Direct Compaction）。第一次尝试是异步的。
    page = __alloc_pages_direct_compact(gfp_mask, order,
                        zonelist, high_zoneidx,
                        nodemask,
                        alloc_flags, preferred_zone,
                        migratetype, sync_migration,
                        &deferred_compaction,
                        &did_some_progress);
    if (page)
        goto got_pg;
    // 设置为同步迁移，以便下次规整尝试是同步的
    sync_migration = true;

    /*
     * If compaction is deferred for high-order allocations, it is because
     * sync compaction recently failed. In this is the case and the caller
     * has requested the system not be heavily disrupted, fail the
     * allocation now instead of entering direct reclaim
     */
    // 如果内存规整被延迟（因为同步规整最近失败），并且调用者不希望系统被重度干扰，则直接失败
    if (deferred_compaction && (gfp_mask & __GFP_NO_KSWAPD))
        goto nopage;

    /* Try direct reclaim and then allocating */
    // 尝试直接内存回收（Direct Reclaim）
    page = __alloc_pages_direct_reclaim(gfp_mask, order,
                        zonelist, high_zoneidx,
                        nodemask,
                        alloc_flags, preferred_zone,
                        migratetype, &did_some_progress);
    if (page)
        goto got_pg;

    /*
     * If we failed to make any progress reclaiming, then we are
     * running out of options and have to consider going OOM
     */
    // 如果没有取得任何回收进展
    if (!did_some_progress) {
        // 如果允许进行文件系统操作 (__GFP_FS) 且允许重试 (!__GFP_NORETRY)
        if ((gfp_mask & __GFP_FS) && !(gfp_mask & __GFP_NORETRY)) {
            // 如果 OOM killer 被禁用，则直接失败
            if (oom_killer_disabled)
                goto nopage;
            /* Coredumps can quickly deplete all memory reserves */
            // 如果任务正在生成核心转储 (PF_DUMPCORE) 且不是 __GFP_NOFAIL，则直接失败
            if ((current->flags & PF_DUMPCORE) &&
                !(gfp_mask & __GFP_NOFAIL))
                goto nopage;
            // 尝试调用 OOM killer
            page = __alloc_pages_may_oom(gfp_mask, order,
                            zonelist, high_zoneidx,
                            nodemask, preferred_zone,
                            migratetype);
            if (page)
                goto got_pg;

            if (!(gfp_mask & __GFP_NOFAIL)) {
                /*
                 * The oom killer is not called for high-order
                 * allocations that may fail, so if no progress
                 * is being made, there are no other options and
                 * retrying is unlikely to help.
                 */
                // 如果是高阶（大块）分配且没有进展，重试意义不大，直接失败
                if (order > PAGE_ALLOC_COSTLY_ORDER)
                    goto nopage;
                /*
                 * The oom killer is not called for lowmem
                 * allocations to prevent needlessly killing
                 * innocent tasks.
                 */
                // 如果是低端内存分配，通常不调用 OOM killer，直接失败
                if (high_zoneidx < ZONE_NORMAL)
                    goto nopage;
            }

            // OOM killer 之后，重试整个分配过程
            goto restart;
        }
    }

    /* Check if we should retry the allocation */
    // 累加本次回收的页数
    pages_reclaimed += did_some_progress;
    // 检查是否应该重试分配
    if (should_alloc_retry(gfp_mask, order, did_some_progress,
                            pages_reclaimed)) {
        /* Wait for some write requests to complete then retry */
        // 等待一些写入请求完成（如果系统拥塞的话），然后重试
        wait_iff_congested(preferred_zone, BLK_RW_ASYNC, HZ/50);
        goto rebalance; // 回到 rebalance 阶段尝试分配
    } else {
        /*
         * High-order allocations do not necessarily loop after
         * direct reclaim and reclaim/compaction depends on compaction
         * being called after reclaim so call directly if necessary
         */
        // 如果不重试，但之前进行了回收（did_some_progress > 0），则再次尝试内存规整
        page = __alloc_pages_direct_compact(gfp_mask, order,
                            zonelist, high_zoneidx,
                            nodemask,
                            alloc_flags, preferred_zone,
                            migratetype, sync_migration,
                            &deferred_compaction,
                            &did_some_progress);
        if (page)
            goto got_pg;
    }

nopage:
    // 如果最终分配失败，发出警告
    warn_alloc_failed(gfp_mask, order, NULL);
    return page; // 返回 NULL
got_pg:
    // 如果分配成功，且启用了 kmemcheck
    if (kmemcheck_enabled)
        // 记录页分配信息
        kmemcheck_pagealloc_alloc(page, order, gfp_mask);
    return page; // 返回分配到的页

}

/*
 * This is the 'heart' of the zoned buddy allocator.
 */
struct page *
__alloc_pages_nodemask(gfp_t gfp_mask, unsigned int order,
               struct zonelist *zonelist, nodemask_t *nodemask)
{
    // 根据 gfp_mask 确定允许分配的最高区域索引
    enum zone_type high_zoneidx = gfp_zone(gfp_mask);
    struct zone *preferred_zone;
    struct page *page = NULL;
    // 根据 gfp_mask 确定页的迁移类型
    int migratetype = allocflags_to_migratetype(gfp_mask);
    unsigned int cpuset_mems_cookie;

    // 过滤掉 gfp_mask 中不允许的标志
    gfp_mask &= gfp_allowed_mask;

    // 记录分配追踪信息
    lockdep_trace_alloc(gfp_mask);

    // 如果设置了 __GFP_WAIT 标志，检查是否允许休眠
    might_sleep_if(gfp_mask & __GFP_WAIT);

    // 检查是否应该故意使分配失败（用于测试或模拟内存不足）
    if (should_fail_alloc_page(gfp_mask, order))
        return NULL;

    /*
     * Check the zones suitable for the gfp_mask contain at least one
     * valid zone. It's possible to have an empty zonelist as a result
     * of GFP_THISNODE and a memoryless node
     */
    // 检查 zonelist 是否为空（可能因为 GFP_THISNODE 导致）
    if (unlikely(!zonelist->_zonerefs->zone))
        return NULL;

retry_cpuset:
    // 获取当前 cpuset 允许的内存节点 cookie
    cpuset_mems_cookie = get_mems_allowed();

    /* The preferred zone is used for statistics later */
    // 找到首选的区域（用于统计和起始搜索）
    first_zones_zonelist(zonelist, high_zoneidx,
                 nodemask ? : &cpuset_current_mems_allowed,
                 &preferred_zone);
    if (!preferred_zone)
        goto out;

    /* First allocation attempt */
    // 第一次尝试分配：使用 LOW 水位线和 ALLOC_CPUSET 限制
    page = get_page_from_freelist(gfp_mask|__GFP_HARDWALL, nodemask, order,
            zonelist, high_zoneidx, ALLOC_WMARK_LOW|ALLOC_CPUSET,
            preferred_zone, migratetype);
    // 如果第一次尝试失败，进入慢速路径
    if (unlikely(!page))
        page = __alloc_pages_slowpath(gfp_mask, order,
                zonelist, high_zoneidx, nodemask,
                preferred_zone, migratetype);

    // 记录页分配追踪事件
    trace_mm_page_alloc(page, order, gfp_mask, migratetype);

out:
    /*
     * When updating a task's mems_allowed, it is possible to race with
     * parallel threads in such a way that an allocation can fail while
     * the mask is being updated. If a page allocation is about to fail,
     * check if the cpuset changed during allocation and if so, retry.
     */
    // 检查 cpuset 允许的内存节点是否在分配过程中发生了变化
    if (unlikely(!put_mems_allowed(cpuset_mems_cookie) && !page))
        // 如果变化且分配失败，则重试整个过程
        goto retry_cpuset;

    return page;
}
EXPORT_SYMBOL(__alloc_pages_nodemask); // 导出函数供内核其他部分使用

/*
 * Common helper functions.
 */
unsigned long __get_free_pages(gfp_t gfp_mask, unsigned int order)
{
    struct page *page;

    /*
     * __get_free_pages() returns a 32-bit address, which cannot represent
     * a highmem page
     */
    // 检查 gfp_mask 是否包含 __GFP_HIGHMEM。__get_free_pages 不支持高端内存
    VM_BUG_ON((gfp_mask & __GFP_HIGHMEM) != 0);

    // 调用底层页分配函数
    page = alloc_pages(gfp_mask, order);
    if (!page)
        return 0;
    // 返回页的虚拟地址
    return (unsigned long) page_address(page);
}
EXPORT_SYMBOL(__get_free_pages); // 导出函数

unsigned long get_zeroed_page(gfp_t gfp_mask)
{
    // 分配一个 0 阶（一页）的内存，并保证内容清零
    return __get_free_pages(gfp_mask | __GFP_ZERO, 0);
}
EXPORT_SYMBOL(get_zeroed_page); // 导出函数

void __free_pages(struct page *page, unsigned int order)
{
    // 减少页的引用计数，如果引用计数降为 0
    if (put_page_testzero(page)) {
        if (order == 0)
            // 释放 0 阶（一页）内存，使用热/冷列表
            free_hot_cold_page(page, 0);
        else
            // 释放高阶内存
            __free_pages_ok(page, order);
    }
}

EXPORT_SYMBOL(__free_pages); // 导出函数

void free_pages(unsigned long addr, unsigned int order)
{
    if (addr != 0) {
        // 检查地址是否有效
        VM_BUG_ON(!virt_addr_valid((void *)addr));
        // 将虚拟地址转换为 page 结构体，然后释放页
        __free_pages(virt_to_page((void *)addr), order);
    }
}

EXPORT_SYMBOL(free_pages); // 导出函数

static void *make_alloc_exact(unsigned long addr, unsigned order, size_t size)
{
    if (addr) {
        // 计算分配的总大小（以字节为单位）
        unsigned long alloc_end = addr + (PAGE_SIZE << order);
        // 计算实际使用的、页对齐后的结束地址
        unsigned long used = addr + PAGE_ALIGN(size);

        // 分割分配到的高阶页
        split_page(virt_to_page((void *)addr), order);
        // 释放未使用的部分
        while (used < alloc_end) {
            // 释放每一页
            free_page(used);
            used += PAGE_SIZE;
        }
    }
    // 返回起始地址
    return (void *)addr;
}
/**
 * alloc_pages_exact - allocate an exact number physically-contiguous pages.
 * @size: the number of bytes to allocate
 * @gfp_mask: GFP flags for the allocation
 *
 * This function is similar to alloc_pages(), except that it allocates the
 * minimum number of pages to satisfy the request. alloc_pages() can only
 * allocate memory in power-of-two pages.
 *
 * This function is also limited by MAX_ORDER.
 *
 * Memory allocated by this function must be released by free_pages_exact().
 */
void *alloc_pages_exact(size_t size, gfp_t gfp_mask)
{
    // 计算满足 size 所需的最小页阶 (order)，即 2^order >= size/PAGE_SIZE
    unsigned int order = get_order(size);
    unsigned long addr;

    // 分配 2^order 个连续页，返回其虚拟地址
    addr = __get_free_pages(gfp_mask, order);
    // 对分配到的块进行处理：将多余的页分裂并释放，只保留恰好能容纳 size 的部分
    return make_alloc_exact(addr, order, size);
}
EXPORT_SYMBOL(alloc_pages_exact);

/**
 * alloc_pages_exact_nid - allocate an exact number of physically-contiguous
 * pages on a node.
 * @nid: the preferred node ID where memory should be allocated
 * @size: the number of bytes to allocate
 * @gfp_mask: GFP flags for the allocation
 *
 * Like alloc_pages_exact(), but try to allocate on node nid first before falling
 * back.
 * Note this is not alloc_pages_exact_node() which allocates on a specific node,
 * but is not exact.
 */
void *alloc_pages_exact_nid(int nid, size_t size, gfp_t gfp_mask)
{
    // 计算满足 size 所需的最小页阶
    unsigned order = get_order(size);
    struct page *p = alloc_pages_node(nid, gfp_mask, order); // 尝试在特定节点 nid 上分配页
    if (!p)
        return NULL; // 如果分配失败，返回 NULL
    // 对分配到的块进行处理：释放多余的页
    return make_alloc_exact((unsigned long)page_address(p), order, size);
}
EXPORT_SYMBOL(alloc_pages_exact_nid);

/**
 * free_pages_exact - release memory allocated via alloc_pages_exact()
 * @virt: the value returned by alloc_pages_exact.
 * @size: size of allocation, same value as passed to alloc_pages_exact().
 *
 * Release the memory allocated by a previous call to alloc_pages_exact.
 */
void free_pages_exact(void *virt, size_t size)
{
    unsigned long addr = (unsigned long)virt;
    // 计算分配区域页对齐后的结束地址
    unsigned long end = addr + PAGE_ALIGN(size);

    // 逐页释放内存
    while (addr < end) {
        free_page(addr); // 释放当前页
        addr += PAGE_SIZE;
    }
}
EXPORT_SYMBOL(free_pages_exact);

// 计算给定区域偏移量 (offset) 内的空闲页面数（减去高水位线）
static unsigned int nr_free_zone_pages(int offset)
{
    struct zoneref *z;
    struct zone *zone;

    /* Just pick one node, since fallback list is circular */
    unsigned int sum = 0;

    // 获取当前 NUMA 节点（或默认节点）的 zonelist
    struct zonelist *zonelist = node_zonelist(numa_node_id(), GFP_KERNEL);

    // 遍历 zonelist 中所有满足 offset 要求的区域
    for_each_zone_zonelist(zone, z, zonelist, offset) {
        unsigned long size = zone->present_pages; // 区域内的总页数
        unsigned long high = high_wmark_pages(zone); // 区域的高水位线页数
        // 如果当前页数大于高水位线，则将超出高水位线的部分计入空闲页总和
        if (size > high)
            sum += size - high;
    }

    return sum;
}

/*
 * Amount of free RAM allocatable within ZONE_DMA and ZONE_NORMAL
 */
// 返回 ZONE_DMA 和 ZONE_NORMAL 区域内可分配的空闲内存量
unsigned int nr_free_buffer_pages(void)
{
    // GFP_USER 对应的区域是 ZONE_DMA 和 ZONE_NORMAL
    return nr_free_zone_pages(gfp_zone(GFP_USER));
}
EXPORT_SYMBOL_GPL(nr_free_buffer_pages);

/*
 * Amount of free RAM allocatable within all zones
 */
// 返回所有区域内可分配的空闲内存量（包括高端内存）
unsigned int nr_free_pagecache_pages(void)
{
    // GFP_HIGHUSER_MOVABLE 对应的区域包括所有区域
    return nr_free_zone_pages(gfp_zone(GFP_HIGHUSER_MOVABLE));
}

// 辅助函数：如果启用了 NUMA，打印节点 ID
static inline void show_node(struct zone *zone)
{
    if (NUMA_BUILD)
        printk("Node %d ", zone_to_nid(zone));
}

// 获取系统内存信息，填充到 struct sysinfo 结构体中
void si_meminfo(struct sysinfo *val)
{
    val->totalram = totalram_pages; // 总物理内存页数
    val->sharedram = 0;             // 共享内存页数 (已废弃/通常为 0)
    val->freeram = global_page_state(NR_FREE_PAGES); // 全局空闲页数
    val->bufferram = nr_blockdev_pages();           // 块设备使用的页数 (buffer pages)
    val->totalhigh = totalhigh_pages;               // 总高端内存页数
    val->freehigh = nr_free_highpages();            // 空闲高端内存页数
    val->mem_unit = PAGE_SIZE;                      // 内存单位（字节/页大小）
}

EXPORT_SYMBOL(si_meminfo);

#ifdef CONFIG_NUMA
// 获取特定 NUMA 节点的内存信息
void si_meminfo_node(struct sysinfo *val, int nid)
{
    pg_data_t *pgdat = NODE_DATA(nid); // 获取节点数据结构

    val->totalram = pgdat->node_present_pages; // 节点的总页数
    val->freeram = node_page_state(nid, NR_FREE_PAGES); // 节点的空闲页数
#ifdef CONFIG_HIGHMEM
    // 如果支持高端内存，设置节点的高端内存信息
    val->totalhigh = pgdat->node_zones[ZONE_HIGHMEM].present_pages;
    val->freehigh = zone_page_state(&pgdat->node_zones[ZONE_HIGHMEM],
             NR_FREE_PAGES);
#else
    // 否则，高端内存为 0
    val->totalhigh = 0;
    val->freehigh = 0;
#endif
    val->mem_unit = PAGE_SIZE; // 内存单位
}
#endif

/*
 * Determine whether the node should be displayed or not, depending on whether
 * SHOW_MEM_FILTER_NODES was passed to show_free_areas().
 */
// 判断是否应该跳过显示某个节点（基于 cpuset 过滤器）
bool skip_free_areas_node(unsigned int flags, int nid)
{
    bool ret = false;
    unsigned int cpuset_mems_cookie;

    // 如果没有设置 SHOW_MEM_FILTER_NODES 标志，则不跳过
    if (!(flags & SHOW_MEM_FILTER_NODES))
        goto out;

    do {
        // 获取当前 cpuset 允许的内存节点 cookie
        cpuset_mems_cookie = get_mems_allowed();
        // 检查当前节点的 ID 是否不在 cpuset 允许的节点掩码中
        ret = !node_isset(nid, cpuset_current_mems_allowed);
    // 如果 cpuset 允许的节点掩码在检查期间发生了变化，则重试
    } while (!put_mems_allowed(cpuset_mems_cookie));
out:
    return ret;
}

// 将页数转换为 KB
#define K(x) ((x) << (PAGE_SHIFT-10))

/*
 * Show free area list (used inside shift_scroll-lock stuff)
 * We also calculate the percentage fragmentation. We do this by counting the
 * memory on each free list with the exception of the first item on the list.
 * Suppresses nodes that are not allowed by current's cpuset if
 * SHOW_MEM_FILTER_NODES is passed.
 */
// 显示空闲区域列表（内存状态）
void show_free_areas(unsigned int filter)
{
    int cpu;
    struct zone *zone;

    // --- 第一部分：显示每个区域的 per-cpu 内存 (PCP) 状态 ---
    for_each_populated_zone(zone) {
        // 如果需要过滤且该节点不允许，则跳过
        if (skip_free_areas_node(filter, zone_to_nid(zone)))
            continue;
        show_node(zone); // 显示节点 ID
        printk("%s per-cpu:\n", zone->name); // 区域名称

        for_each_online_cpu(cpu) {
            struct per_cpu_pageset *pageset;

            pageset = per_cpu_ptr(zone->pageset, cpu); // 获取 CPU 对应的 per-cpu 页集合

            // 打印每个 CPU 的 PCP 状态：hi (高水位线), btch (批量值), usd (当前使用页数)
            printk("CPU %4d: hi:%5d, btch:%4d usd:%4d\n",
                     cpu, pageset->pcp.high,
                     pageset->pcp.batch, pageset->pcp.count);
        }
    }

    // --- 第二部分：显示全局内存统计信息 (以页为单位) ---
    printk("active_anon:%lu inactive_anon:%lu isolated_anon:%lu\n"
        " active_file:%lu inactive_file:%lu isolated_file:%lu\n"
        " unevictable:%lu"
        " dirty:%lu writeback:%lu unstable:%lu\n"
        " free:%lu slab_reclaimable:%lu slab_unreclaimable:%lu\n"
        " mapped:%lu shmem:%lu pagetables:%lu bounce:%lu\n",
        global_page_state(NR_ACTIVE_ANON),      // 活跃匿名页
        global_page_state(NR_INACTIVE_ANON),    // 不活跃匿名页
        global_page_state(NR_ISOLATED_ANON),    // 被隔离的匿名页
        global_page_state(NR_ACTIVE_FILE),      // 活跃文件页
        global_page_state(NR_INACTIVE_FILE),    // 不活跃文件页
        global_page_state(NR_ISOLATED_FILE),    // 被隔离的文件页
        global_page_state(NR_UNEVICTABLE),      // 不可回收页
        global_page_state(NR_FILE_DIRTY),       // 脏页
        global_page_state(NR_WRITEBACK),        // 回写中的页
        global_page_state(NR_UNSTABLE_NFS),     // 不稳定 NFS 页
        global_page_state(NR_FREE_PAGES),       // 空闲页
        global_page_state(NR_SLAB_RECLAIMABLE), // 可回收的 Slab 内存
        global_page_state(NR_SLAB_UNRECLAIMABLE), // 不可回收的 Slab 内存
        global_page_state(NR_FILE_MAPPED),      // 映射的文件页
        global_page_state(NR_SHMEM),            // 共享内存页 (shmem)
        global_page_state(NR_PAGETABLE),        // 页表页
        global_page_state(NR_BOUNCE));          // Bounce 缓冲区页

    // --- 第三部分：显示每个区域的详细内存统计信息 (以 KB 为单位) ---
    for_each_populated_zone(zone) {
        int i;

        if (skip_free_areas_node(filter, zone_to_nid(zone)))
            continue;
        show_node(zone);
        printk("%s"
            " free:%lukB"              // 当前空闲页 (KB)
            " min:%lukB"               // 最小水位线 (KB)
            " low:%lukB"               // 低水位线 (KB)
            " high:%lukB"              // 高水位线 (KB)
            " active_anon:%lukB"
            " inactive_anon:%lukB"
            " active_file:%lukB"
            " inactive_file:%lukB"
            " unevictable:%lukB"
            " isolated(anon):%lukB"
            " isolated(file):%lukB"
            " present:%lukB"           // 区域内的总页数 (KB)
            " mlocked:%lukB"           // 内存锁定的页 (KB)
            " dirty:%lukB"
            " writeback:%lukB"
            " mapped:%lukB"
            " shmem:%lukB"
            " slab_reclaimable:%lukB"
            " slab_unreclaimable:%lukB"
            " kernel_stack:%lukB"      // 内核栈使用内存 (KB)
            " pagetables:%lukB"
            " unstable:%lukB"
            " bounce:%lukB"
            " writeback_tmp:%lukB"     // 临时回写页 (KB)
            " pages_scanned:%lu"       // 扫描过的页数
            " all_unreclaimable? %s"   // 是否所有页都不可回收
            "\n",
            zone->name,
            K(zone_page_state(zone, NR_FREE_PAGES)),
            K(min_wmark_pages(zone)),
            K(low_wmark_pages(zone)),
            K(high_wmark_pages(zone)),
            K(zone_page_state(zone, NR_ACTIVE_ANON)),
            K(zone_page_state(zone, NR_INACTIVE_ANON)),
            K(zone_page_state(zone, NR_ACTIVE_FILE)),
            K(zone_page_state(zone, NR_INACTIVE_FILE)),
            K(zone_page_state(zone, NR_UNEVICTABLE)),
            K(zone_page_state(zone, NR_ISOLATED_ANON)),
            K(zone_page_state(zone, NR_ISOLATED_FILE)),
            K(zone->present_pages),
            K(zone_page_state(zone, NR_MLOCK)),
            K(zone_page_state(zone, NR_FILE_DIRTY)),
            K(zone_page_state(zone, NR_WRITEBACK)),
            K(zone_page_state(zone, NR_FILE_MAPPED)),
            K(zone_page_state(zone, NR_SHMEM)),
            K(zone_page_state(zone, NR_SLAB_RECLAIMABLE)),
            K(zone_page_state(zone, NR_SLAB_UNRECLAIMABLE)),
            zone_page_state(zone, NR_KERNEL_STACK) *
                THREAD_SIZE / 1024,
            K(zone_page_state(zone, NR_PAGETABLE)),
            K(zone_page_state(zone, NR_UNSTABLE_NFS)),
            K(zone_page_state(zone, NR_BOUNCE)),
            K(zone_page_state(zone, NR_WRITEBACK_TEMP)),
            zone->pages_scanned,
            (zone->all_unreclaimable ? "yes" : "no")
            );
        // 打印低端内存保留数组 (lowmem_reserve)
        printk("lowmem_reserve[]:");
        for (i = 0; i < MAX_NR_ZONES; i++)
            printk(" %lu", zone->lowmem_reserve[i]);
        printk("\n");
    }

    // --- 第四部分：显示伙伴系统的空闲块分布 (用于评估内存碎片) ---
    for_each_populated_zone(zone) {
        unsigned long nr[MAX_ORDER], flags, order, total = 0;

        if (skip_free_areas_node(filter, zone_to_nid(zone)))
            continue;
        show_node(zone);
        printk("%s: ", zone->name);

        // 加锁保护 buddy system 结构
        spin_lock_irqsave(&zone->lock, flags);
        for (order = 0; order < MAX_ORDER; order++) {
            // 统计每个 order 下的空闲块数量
            nr[order] = zone->free_area[order].nr_free;
            total += nr[order] << order; // 累加总空闲页数
        }
        spin_unlock_irqrestore(&zone->lock, flags);
        // 打印每个 order 的空闲块数量和大小
        for (order = 0; order < MAX_ORDER; order++)
            printk("%lu*%lukB ", nr[order], K(1UL) << order);
        printk("= %lukB\n", K(total)); // 打印区域内 buddy system 的总空闲内存
    }

    // 打印总文件页缓存页数
    printk("%ld total pagecache pages\n", global_page_state(NR_FILE_PAGES));

    // 打印 swap 缓存信息
    show_swap_cache_info();
}

// 设置 zoneref 结构体中的 zone 指针和 zone 索引
static void zoneref_set_zone(struct zone *zone, struct zoneref *zoneref)
{
    zoneref->zone = zone;
    zoneref->zone_idx = zone_idx(zone);
}
/*
 * Builds allocation fallback zone lists.
 *
 * Add all populated zones of a node to the zonelist.
 */
// 将一个节点 (pgdat) 中所有实际包含内存的区域 (zone) 添加到 zonelist 中
static int build_zonelists_node(pg_data_t *pgdat, struct zonelist *zonelist,
                 int nr_zones, enum zone_type zone_type)
{
    struct zone *zone;

    BUG_ON(zone_type >= MAX_NR_ZONES); // 确保 zone_type 不越界
    zone_type++; // zone_type 初始指向要处理的最高区域类型+1，循环会递减

    do {
        zone_type--;
        // 获取当前区域
        zone = pgdat->node_zones + zone_type;
        // 如果该区域实际包含页帧 (populated)
        if (populated_zone(zone)) {
            // 将该区域添加到 zonelist 中，并更新 nr_zones 计数
            zoneref_set_zone(zone,
                &zonelist->_zonerefs[nr_zones++]);
            // 检查并更新最高区域的索引
            check_highest_zone(zone_type);
        }

    // 从高区域类型 (如 ZONE_HIGHMEM) 遍历到低区域类型 (ZONE_DMA)
    } while (zone_type);
    return nr_zones; // 返回 zonelist 中已添加的区域总数
}


/*
 * zonelist_order:
 * 0 = automatic detection of better ordering.
 * 1 = order by ([node] distance, -zonetype)
 * 2 = order by (-zonetype, [node] distance)
 *
 * If not NUMA, ZONELIST_ORDER_ZONE and ZONELIST_ORDER_NODE will create
 * the same zonelist. So only NUMA can configure this param.
 */
#define ZONELIST_ORDER_DEFAULT  0 // 默认顺序，自动选择
#define ZONELIST_ORDER_NODE     1 // 优先考虑节点局部性
#define ZONELIST_ORDER_ZONE     2 // 优先考虑区域类型（如 ZONE_DMA, ZONE_NORMAL）

/* zonelist order in the kernel.
 * set_zonelist_order() will set this to NODE or ZONE.
 */
static int current_zonelist_order = ZONELIST_ORDER_DEFAULT; // 内核中使用的当前 zonelist 顺序
static char zonelist_order_name[3][8] = {"Default", "Node", "Zone"}; // 顺序名称

#ifdef CONFIG_NUMA
/* The value user specified ....changed by config */
static int user_zonelist_order = ZONELIST_ORDER_DEFAULT; // 用户通过命令行或 sysctl 指定的顺序
/* string for sysctl */
#define NUMA_ZONELIST_ORDER_LEN 16
char numa_zonelist_order[16] = "default"; // 用于 sysctl 显示的字符串

/*
 * interface for configure zonelist ordering.
 * command line option "numa_zonelist_order"
 * = "[dD]efault   - default, automatic configuration.
 * = "[nN]ode  - order by node locality, then by zone within node
 * = "[zZ]one      - order by zone, then by locality within zone
 */

// 解析用户输入的 numa_zonelist_order 字符串
static int __parse_numa_zonelist_order(char *s)
{
    if (*s == 'd' || *s == 'D') {
        user_zonelist_order = ZONELIST_ORDER_DEFAULT;
    } else if (*s == 'n' || *s == 'N') {
        user_zonelist_order = ZONELIST_ORDER_NODE;
    } else if (*s == 'z' || *s == 'Z') {
        user_zonelist_order = ZONELIST_ORDER_ZONE;
    } else {
        // 如果是无效值，打印警告信息
        printk(KERN_WARNING
            "Ignoring invalid numa_zonelist_order value:  "
            "%s\n", s);
        return -EINVAL;
    }
    return 0;
}

// 启动时通过内核命令行参数设置 numa_zonelist_order
static __init int setup_numa_zonelist_order(char *s)
{
    int ret;

    if (!s)
        return 0;

    ret = __parse_numa_zonelist_order(s);
    if (ret == 0)
        // 如果解析成功，则保存字符串
        strlcpy(numa_zonelist_order, s, NUMA_ZONELIST_ORDER_LEN);

    return ret;
}
early_param("numa_zonelist_order", setup_numa_zonelist_order); // 注册为早期参数

/*
 * sysctl handler for numa_zonelist_order
 */
// 处理 sysctl 对 /proc/sys/vm/numa_zonelist_order 的读写
int numa_zonelist_order_handler(ctl_table *table, int write,
        void __user *buffer, size_t *length,
        loff_t *ppos)
{
    char saved_string[NUMA_ZONELIST_ORDER_LEN];
    int ret;
    static DEFINE_MUTEX(zl_order_mutex); // 保护 sysctl 访问的互斥锁

    mutex_lock(&zl_order_mutex);
    if (write)
        // 如果是写入操作，先保存旧值
        strcpy(saved_string, (char*)table->data);
    
    // 执行默认的 proc_dostring 操作（读或写）
    ret = proc_dostring(table, write, buffer, length, ppos);
    if (ret)
        goto out;
    
    if (write) {
        int oldval = user_zonelist_order;
        // 尝试解析新写入的值
        if (__parse_numa_zonelist_order((char*)table->data)) {
            /*
             * bogus value.  restore saved string
             */
            // 如果新值无效，恢复旧的字符串和 user_zonelist_order
            strncpy((char*)table->data, saved_string,
                NUMA_ZONELIST_ORDER_LEN);
            user_zonelist_order = oldval;
        } else if (oldval != user_zonelist_order) {
            // 如果新值有效且顺序发生了变化
            mutex_lock(&zonelists_mutex);
            // 重建所有节点的 zonelist
            build_all_zonelists(NULL);
            mutex_unlock(&zonelists_mutex);
        }
    }
out:
    mutex_unlock(&zl_order_mutex);
    return ret;
}


#define MAX_NODE_LOAD (nr_online_nodes) // 最大节点负载（等于在线节点数）
static int node_load[MAX_NUMNODES]; // 存储每个节点的当前负载（分配压力）

/**
 * find_next_best_node - find the next node that should appear in a given node's fallback list
 * @node: node whose fallback list we're appending
 * @used_node_mask: nodemask_t of already used nodes
 *
 * We use a number of factors to determine which is the next node that should
 * appear on a given node's fallback list. The node should not have appeared
 * already in @node's fallback list, and it should be the next closest node
 * according to the distance array (which contains arbitrary distance values
 * from each node to each node in the system), and should also prefer nodes
 * with no CPUs, since presumably they'll have very little allocation pressure
 * on them otherwise.
 * It returns -1 if no node is found.
 */
// 找到在给定节点的备用 (fallback) 列表中应出现的下一个最佳节点
static int find_next_best_node(int node, nodemask_t *used_node_mask)
{
    int n, val;
    int min_val = INT_MAX; // 最小值（最低成本）
    int best_node = -1;
    const struct cpumask *tmp = cpumask_of_node(0); // 临时 cpumask 指针

    /* Use the local node if we haven't already */
    // 优先使用本地节点 (node) 作为第一个备用节点
    if (!node_isset(node, *used_node_mask)) {
        node_set(node, *used_node_mask);
        return node;
    }

    // 遍历所有具有高内存 (N_HIGH_MEMORY) 的在线节点
    for_each_node_state(n, N_HIGH_MEMORY) {

        /* Don't want a node to appear more than once */
        // 如果该节点已经被使用，跳过
        if (node_isset(n, *used_node_mask))
            continue;

        /* Use the distance array to find the distance */
        // 获取当前节点到目标节点 n 的距离 (node_distance)
        val = node_distance(node, n);

        /* Penalize nodes under us ("prefer the next node") */
        // 对 ID 小于当前 node 的节点进行惩罚（用于打破平局，确保稳定性）
        val += (n < node);

        /* Give preference to headless and unused nodes */
        // 获取目标节点 n 的 CPU 掩码
        tmp = cpumask_of_node(n);
        // 如果该节点上有 CPU，增加惩罚值（倾向于选择没有 CPU 的节点，因为其分配压力较小）
        if (!cpumask_empty(tmp))
            val += PENALTY_FOR_NODE_WITH_CPUS;

        /* Slight preference for less loaded node */
        // 放大距离和 CPU 惩罚，然后加上节点负载 (node_load[n])
        // 这意味着更低的负载会带来细微的偏好
        val *= (MAX_NODE_LOAD*MAX_NUMNODES);
        val += node_load[n];

        // 找到具有最小成本（最小 val）的节点
        if (val < min_val) {
            min_val = val;
            best_node = n;
        }
    }

    // 如果找到了最佳节点，将其标记为已使用
    if (best_node >= 0)
        node_set(best_node, *used_node_mask);

    return best_node;
}


/*
 * Build zonelists ordered by node and zones within node.
 * This results in maximum locality--normal zone overflows into local
 * DMA zone, if any--but risks exhausting DMA zone.
 */
// 构建以节点顺序为主的 zonelist（NODE order）
// 这保证了最大的局部性：分配失败时，优先尝试本节点内的较低区域，而不是远程节点
static void build_zonelists_in_node_order(pg_data_t *pgdat, int node)
{
    int j;
    struct zonelist *zonelist;

    // zonelist[0] 是默认的 zonelist
    zonelist = &pgdat->node_zonelists[0];
    
    // 找到当前 zonelist 中第一个空闲的 zoneref 槽位
    for (j = 0; zonelist->_zonerefs[j].zone != NULL; j++)
        ;
        
    // 将节点 node 的所有区域（从最高到最低）添加到 zonelist 中
    j = build_zonelists_node(NODE_DATA(node), zonelist, j,
                             MAX_NR_ZONES - 1);
    // 以 NULL 标记 zonelist 的结束
    zonelist->_zonerefs[j].zone = NULL;
    zonelist->_zonerefs[j].zone_idx = 0;
}

/*
 * Build gfp_thisnode zonelists
 */
// 构建仅包含本节点的 zonelist (gfp_thisnode)，用于 __GFP_THISNODE 标志
static void build_thisnode_zonelists(pg_data_t *pgdat)
{
    int j;
    struct zonelist *zonelist;

    // zonelist[1] 是用于 __GFP_THISNODE 的 zonelist
    zonelist = &pgdat->node_zonelists[1];
    // 将 pgdat 节点的所有区域（从最高到最低）添加到 zonelist 中，从索引 0 开始
    j = build_zonelists_node(pgdat, zonelist, 0, MAX_NR_ZONES - 1);
    // 以 NULL 标记 zonelist 的结束
    zonelist->_zonerefs[j].zone = NULL;
    zonelist->_zonerefs[j].zone_idx = 0;
}
/*
 * Build zonelists ordered by zone and nodes within zones.
 * This results in conserving DMA zone[s] until all Normal memory is
 * exhausted, but results in overflowing to remote node while memory
 * may still exist in local DMA zone.
 */
// 静态数组，用于保存 NUMA 节点（Node）的访问顺序
static int node_order[MAX_NUMNODES];

// 按照区域 (zone) 优先的顺序构建 Zonelist
static void build_zonelists_in_zone_order(pg_data_t *pgdat, int nr_nodes)
{
	int pos, j, node;
	int zone_type; 			/* needs to be signed */ // 区域类型，需要是有符号整数
	struct zone *z;
	struct zonelist *zonelist;

	// 获取当前内存节点 (pgdat) 的第一个 zonelist (通常是通用的 zonelist)
	zonelist = &pgdat->node_zonelists[0];
	pos = 0; // zonelist 中 zoneref 的当前位置

	// 从最高级别的区域类型 (ZONE_HIGHMEM 或类似的最高类型) 开始遍历到最低级别 (ZONE_DMA)
	for (zone_type = MAX_NR_ZONES - 1; zone_type >= 0; zone_type--) {
		// 遍历已经确定的节点顺序 (node_order 数组中保存的节点 ID)
		for (j = 0; j < nr_nodes; j++) {
			node = node_order[j]; // 获取下一个要处理的节点 ID
			// 获取该节点上特定 zone_type 的内存区域
			z = &NODE_DATA(node)->node_zones[zone_type];
			// 如果该内存区域 (zone) 存在且已被填充 (有实际的页框)
			if (populated_zone(z)) {
				// 将该 zone 添加到 zonelist 中
				zoneref_set_zone(z,
					&zonelist->_zonerefs[pos++]);
				// 检查并更新最高级别的区域类型 (用于分配限制等)
				check_highest_zone(zone_type);
			}
		}
	}
	// 在 zonelist 数组的末尾添加一个 NULL 标记，表示列表结束
	zonelist->_zonerefs[pos].zone = NULL;
	zonelist->_zonerefs[pos].zone_idx = 0;
}

// 决定默认的 Zonelist 顺序 (区域优先或节点优先)
static int default_zonelist_order(void)
{
	int nid, zone_type;
	unsigned long low_kmem_size,total_size;
	struct zone *z;
	int average_size;
	/*
	 * ZONE_DMA and ZONE_DMA32 can be very small area in the system.
	 * If they are really small and used heavily, the system can fall
	 * into OOM very easily.
	 * This function detect ZONE_DMA/DMA32 size and configures zone order.
	 */
	// 检查系统中是否存在 ZONE_NORMAL？ (例如，PPC 可能只有 DMA 区域)
	low_kmem_size = 0; // 低端内存（DMA/DMA32）的总大小
	total_size = 0; // 所有区域的总大小

	// 遍历所有在线的 NUMA 节点
	for_each_online_node(nid) {
		// 遍历节点上的所有区域类型
		for (zone_type = 0; zone_type < MAX_NR_ZONES; zone_type++) {
			z = &NODE_DATA(nid)->node_zones[zone_type];
			if (populated_zone(z)) {
				// 统计 DMA/DMA32 区域（低于 ZONE_NORMAL）的大小
				if (zone_type < ZONE_NORMAL)
					low_kmem_size += z->present_pages;
				// 统计所有区域的总大小
				total_size += z->present_pages;
			} else if (zone_type == ZONE_NORMAL) {
				/*
				 * If any node has only lowmem, then node order
				 * is preferred to allow kernel allocations
				 * locally; otherwise, they can easily infringe
				 * on other nodes when there is an abundance of
				 * lowmem available to allocate from.
				 */
				// 如果某个节点只有低端内存 (ZONE_DMA/DMA32)，而没有 ZONE_NORMAL，
				// 则倾向于使用**节点优先**的顺序 (ZONELIST_ORDER_NODE)，
				// 以允许内核分配在本地进行。
				return ZONELIST_ORDER_NODE;
			}
		}
	}
	// 如果没有 DMA 区域，或者 DMA/DMA32 区域相对较大 (> 总内存的 50%)
	if (!low_kmem_size || 	/* there are no DMA area. */
		low_kmem_size > total_size/2) /* DMA/DMA32 is big. */
		return ZONELIST_ORDER_NODE; // 使用**节点优先**顺序

	/*
	 * look into each node's config.
	 * If there is a node whose DMA/DMA32 memory is very big area on
	 * local memory, NODE_ORDER may be suitable.
	 */
	// 查看每个节点的配置。如果某个节点的 DMA/DMA32 内存占其本地内存的比例非常大，
	// 可能也适合使用**节点优先** (NODE_ORDER)。

	// 计算平均大小 (用于忽略非常小的节点)
	average_size = total_size /
				(nodes_weight(node_states[N_HIGH_MEMORY]) + 1);

	// 再次遍历所有在线节点，进行更细致的检查
	for_each_online_node(nid) {
		low_kmem_size = 0;
		total_size = 0;
		for (zone_type = 0; zone_type < MAX_NR_ZONES; zone_type++) {
			z = &NODE_DATA(nid)->node_zones[zone_type];
			if (populated_zone(z)) {
				if (zone_type < ZONE_NORMAL)
					low_kmem_size += z->present_pages;
				total_size += z->present_pages;
			}
		}
		// 如果存在 DMA/DMA32 区域，且该节点的总大小大于平均大小 (不是小节点)，
		// 并且 DMA/DMA32 区域占本地总大小的比例超过 70%
		if (low_kmem_size &&
			total_size > average_size && /* ignore small node */
			low_kmem_size > total_size * 70/100)
			return ZONELIST_ORDER_NODE; // 使用**节点优先**顺序
	}
	// 否则，使用**区域优先**顺序 (倾向于将 DMA 区域保留到最后使用)
	return ZONELIST_ORDER_ZONE;
}

// 设置 Zonelist 的顺序 (根据用户配置或默认策略)
static void set_zonelist_order(void)
{
	// 如果用户没有明确指定，则使用默认策略
	if (user_zonelist_order == ZONELIST_ORDER_DEFAULT)
		current_zonelist_order = default_zonelist_order();
	else
		// 否则使用用户指定的顺序
		current_zonelist_order = user_zonelist_order;
}

// 构建给定内存节点 (pgdat) 的所有 Zonelist
static void build_zonelists(pg_data_t *pgdat)
{
	int j, node, load;
	enum zone_type i;
	nodemask_t used_mask; // 用于跟踪已处理的节点
	int local_node, prev_node;
	struct zonelist *zonelist;
	int order = current_zonelist_order; // 当前 Zonelist 顺序策略 (区域/节点优先)

	/* initialize zonelists */
	// 初始化所有 zonelists (包括带标志位的 zonelist)
	for (i = 0; i < MAX_ZONELISTS; i++) {
		zonelist = pgdat->node_zonelists + i;
		// 设置列表的第一个元素为 NULL 终止符
		zonelist->_zonerefs[0].zone = NULL;
		zonelist->_zonerefs[0].zone_idx = 0;
	}

	/* NUMA-aware ordering of nodes */
	// NUMA 感知的节点排序
	local_node = pgdat->node_id; // 当前正在构建 zonelist 的本地节点 ID
	load = nr_online_nodes; // 负载 (用于轮询)
	prev_node = local_node; // 上一个处理的节点
	nodes_clear(used_mask); // 清空已使用节点掩码

	memset(node_order, 0, sizeof(node_order));
	j = 0;

	// 循环查找下一个最佳节点 (基于 NUMA 距离)
	while ((node = find_next_best_node(local_node, &used_mask)) >= 0) {
		int distance = node_distance(local_node, node); // 本地节点到该节点的距离

		/*
		 * If another node is sufficiently far away then it is better
		 * to reclaim pages in a zone before going off node.
		 */
		// 如果距离足够远，则倾向于在跳到远程节点之前，先在本区域进行页回收 (reclaim)
		if (distance > RECLAIM_DISTANCE)
			zone_reclaim_mode = 1;

		/*
		 * We don't want to pressure a particular node.
		 * So adding penalty to the first node in same
		 * distance group to make it round-robin.
		 */
		// 为了避免对特定节点造成压力，对同一距离组中的第一个节点增加惩罚 (通过设置 node_load)，
		// 实现轮询 (round-robin)
		if (distance != node_distance(local_node, prev_node))
			node_load[node] = load;

		prev_node = node;
		load--; // 递减负载计数

		// 如果采用**节点优先** (ZONELIST_ORDER_NODE) 的顺序
		if (order == ZONELIST_ORDER_NODE)
			// 则直接按节点顺序构建 zonelist (本地所有区域 -> 远程所有区域)
			build_zonelists_in_node_order(pgdat, node);
		else
			// 如果是**区域优先** (ZONELIST_ORDER_ZONE)，则只记住节点的顺序
			node_order[j++] = node; /* remember order */
	}

	// 如果采用**区域优先** (ZONELIST_ORDER_ZONE) 的顺序
	if (order == ZONELIST_ORDER_ZONE) {
		/* calculate node order -- i.e., DMA last! */
		// 则根据之前保存的节点顺序，按区域类型从高到低 (例如 Normal -> DMA) 来构建 zonelist
		build_zonelists_in_zone_order(pgdat, j);
	}

	// 构建该节点上的所有 zonelist (除了通用的 zonelist[0]，还有带标志位的)
	build_thisnode_zonelists(pgdat);
}

/* Construct the zonelist performance cache - see further mmzone.h */
// 构建 Zonelist 性能缓存 (zlcache)
static void build_zonelist_cache(pg_data_t *pgdat)
{
	struct zonelist *zonelist;
	struct zonelist_cache *zlc;
	struct zoneref *z;

	// 获取通用的 zonelist
	zonelist = &pgdat->node_zonelists[0];
	// 设置缓存指针
	zonelist->zlcache_ptr = zlc = &zonelist->zlcache;
	// 清空 fullzones 位图 (表示哪些 zone 已经满了，用于快速跳过)
	bitmap_zero(zlc->fullzones, MAX_ZONES_PER_ZONELIST);

	// 遍历 zonelist 中的所有 zoneref
	for (z = zonelist->_zonerefs; z->zone; z++)
		// 记录每个 zoneref 对应的节点索引 (用于快速查找节点 ID)
		zlc->z_to_n[z - zonelist->_zonerefs] = zonelist_node_idx(z);
}

#ifdef CONFIG_HAVE_MEMORYLESS_NODES
/*
 * Return node id of node used for "local" allocations.
 * I.e., first node id of first zone in arg node's generic zonelist.
 * Used for initializing percpu 'numa_mem', which is used primarily
 * for kernel allocations, so use GFP_KERNEL flags to locate zonelist.
 */
// 返回用于“本地”分配的内存节点 ID
int local_memory_node(int node)
{
	struct zone *zone;

	// 找到给定节点 (node) 的 GFP_KERNEL 标志对应的 zonelist 中的第一个 zone
	(void)first_zones_zonelist(node_zonelist(node, GFP_KERNEL),
					gfp_zone(GFP_KERNEL),
					NULL,
					&zone);
	// 返回该 zone 所属的节点 ID
	return zone->node;
}
#endif

#else 	/* CONFIG_NUMA */

// 非 NUMA 配置下的 Zonelist 顺序设置：始终为区域优先
static void set_zonelist_order(void)
{
	current_zonelist_order = ZONELIST_ORDER_ZONE;
}

// 非 NUMA 配置下的 Zonelist 构建
static void build_zonelists(pg_data_t *pgdat)
{
	int node, local_node;
	enum zone_type j;
	struct zonelist *zonelist;

	local_node = pgdat->node_id;

	zonelist = &pgdat->node_zonelists[0];
	// 首先添加本地节点 (pgdat) 的所有区域，从高到低 (MAX_NR_ZONES-1 到 0)
	j = build_zonelists_node(pgdat, zonelist, 0, MAX_NR_ZONES - 1);

	/*
	 * Now we build the zonelist so that it contains the zones
	 * of all the other nodes.
	 * We don't want to pressure a particular node, so when
	 * building the zones for node N, we make sure that the
	 * zones coming right after the local ones are those from
	 * node N+1 (modulo N)
	 */
	// 接下来添加其他节点的区域，以轮询的方式从本地节点 (local_node) 的下一个节点开始
	for (node = local_node + 1; node < MAX_NUMNODES; node++) {
		if (!node_online(node))
			continue;
		j = build_zonelists_node(NODE_DATA(node), zonelist, j,
							MAX_NR_ZONES - 1);
	}
	// 然后添加从节点 0 到本地节点之前的节点
	for (node = 0; node < local_node; node++) {
		if (!node_online(node))
			continue;
		j = build_zonelists_node(NODE_DATA(node), zonelist, j,
							MAX_NR_ZONES - 1);
	}

	// 列表末尾的 NULL 标记
	zonelist->_zonerefs[j].zone = NULL;
	zonelist->_zonerefs[j].zone_idx = 0;
}

/* non-NUMA variant of zonelist performance cache - just NULL zlcache_ptr */
// 非 NUMA 配置下的 Zonelist 缓存：直接置空指针
static void build_zonelist_cache(pg_data_t *pgdat)
{
	pgdat->node_zonelists[0].zlcache_ptr = NULL;
}

#endif 	/* CONFIG_NUMA */

/*
 * Boot pageset table. One per cpu which is going to be used for all
 * zones and all nodes. The parameters will be set in such a way
 * that an item put on a list will immediately be handed over to
 * the buddy list. This is safe since pageset manipulation is done
 * with interrupts disabled.
 *
 * The boot_pagesets must be kept even after bootup is complete for
 * unused processors and/or zones. They do play a role for bootstrapping
 * hotplugged processors.
 *
 * zoneinfo_show() and maybe other functions do
 * not check if the processor is online before following the pageset pointer.
 * Other parts of the kernel may not check if the zone is available.
 */
// 设置 per-cpu 页集 (pageset) 的辅助函数
static void setup_pageset(struct per_cpu_pageset *p, unsigned long batch);
// 引导 (boot) 页集：每个 CPU 一个，用于引导过程和热插拔
static DEFINE_PER_CPU(struct per_cpu_pageset, boot_pageset);
// 设置 zone 的 per-cpu 页集
static void setup_zone_pageset(struct zone *zone);

/*
 * Global mutex to protect against size modification of zonelists
 * as well as to serialize pageset setup for the new populated zone.
 */
// 全局互斥锁，用于保护 zonelist 的大小修改以及新 zone 的 pageset 设置的串行化
DEFINE_MUTEX(zonelists_mutex);

/* return values int ....just for stop_machine() */
// 内部函数：构建所有 Zonelist (在 stop_machine() 中调用)
static __init_refok int __build_all_zonelists(void *data)
{
	int nid;
	int cpu;

#ifdef CONFIG_NUMA
	// NUMA 负载清零
	memset(node_load, 0, sizeof(node_load));
#endif
	// 遍历所有在线的 NUMA 节点
	for_each_online_node(nid) {
		pg_data_t *pgdat = NODE_DATA(nid);

		// 构建该节点的 zonelist
		build_zonelists(pgdat);
		// 构建该节点的 zonelist 缓存
		build_zonelist_cache(pgdat);
	}

	/*
	 * Initialize the boot_pagesets that are going to be used
	 * for bootstrapping processors. The real pagesets for
	 * each zone will be allocated later when the per cpu
	 * allocator is available.
	 *
	 * boot_pagesets are used also for bootstrapping offline
	 * cpus if the system is already booted because the pagesets
	 * are needed to initialize allocators on a specific cpu too.
	 * F.e. the percpu allocator needs the page allocator which
	 * needs the percpu allocator in order to allocate its pagesets
	 * (a chicken-egg dilemma).
	 */
	// 初始化所有可能 CPU 的 boot_pageset
	for_each_possible_cpu(cpu) {
		// batch 设为 0，意味着每次 put 都立即返回给伙伴系统 (buddy list)
		setup_pageset(&per_cpu(boot_pageset, cpu), 0);

#ifdef CONFIG_HAVE_MEMORYLESS_NODES
		/*
		 * We now know the "local memory node" for each node--
		 * i.e., the node of the first zone in the generic zonelist.
		 * Set up numa_mem percpu variable for on-line cpus. 	During
		 * boot, only the boot cpu should be on-line; 	we'll init the
		 * secondary cpus' numa_mem as they come on-line. 	During
		 * node/memory hotplug, we'll fixup all on-line cpus.
		 */
		// 如果支持无内存节点 (memoryless nodes)，设置在线 CPU 的 numa_mem 变量
		if (cpu_online(cpu))
			set_cpu_numa_mem(cpu, local_memory_node(cpu_to_node(cpu)));
#endif
	}

	return 0;
}

/*
 * Called with zonelists_mutex held always
 * unless system_state == SYSTEM_BOOTING.
 */
// 外部调用函数：构建所有 Zonelist
void __ref build_all_zonelists(void *data)
{
	// 确定 zonelist 的顺序策略 (区域优先/节点优先)
	set_zonelist_order();

	if (system_state == SYSTEM_BOOTING) {
		// 如果是系统引导阶段
		__build_all_zonelists(NULL); // 直接构建
		mminit_verify_zonelist(); // 验证 zonelist
		cpuset_init_current_mems_allowed(); // 初始化当前进程允许的内存节点
	} else {
		// 如果不是引导阶段 (例如内存热插拔)
		/* we have to stop all cpus to guarantee there is no user
		   of zonelist */
		// 必须停止所有 CPU，以保证没有人在使用 zonelist
#ifdef CONFIG_MEMORY_HOTPLUG
		if (data)
			// 如果有数据 (可能是热插拔的 zone)，先设置其 pageset
			setup_zone_pageset((struct zone *)data);
#endif
		// 在所有 CPU 上执行 __build_all_zonelists
		stop_machine(__build_all_zonelists, NULL, NULL);
		/* cpuset refresh routine should be here */
		// (这里可能需要 cpuset 刷新例程)
	}
	// 更新系统总页数
	vm_total_pages = nr_free_pagecache_pages();
	/*
	 * Disable grouping by mobility if the number of pages in the
	 * system is too low to allow the mechanism to work. It would be
	 * more accurate, but expensive to check per-zone. This check is
	 * made on memory-hotadd so a system can start with mobility
	 * disabled and enable it later
	 */
	// 如果系统总页数太少，则禁用页迁移类型分组 (page grouping by mobility)
#if defined(CONFIG_MOBILITY_GROUP_RAMLESS)
	// 如果是无 RAM 系统的配置
	if (vm_total_pages < (pageblock_nr_pages * MIGRATE_TYPES * 2))
#else
	if (vm_total_pages < (pageblock_nr_pages * MIGRATE_TYPES * 8))
#endif
		page_group_by_mobility_disabled = 1;
	else
		page_group_by_mobility_disabled = 0;

	// 打印构建 zonelist 的信息
	printk(KERN_INFO "Built %i zonelists in %s order, mobility grouping %s. "
		"Total pages: %ld\n",
		nr_online_nodes,
		zonelist_order_name[current_zonelist_order],
		page_group_by_mobility_disabled ? "off" : "on",
		vm_total_pages);
#ifdef CONFIG_NUMA
	// 如果是 NUMA 系统，打印策略区域 (policy zone)
	printk("Policy zone: %s\n", zone_names[policy_zone]);
#endif
}
/*
 * Helper functions to size the waitqueue hash table.
 * Essentially these want to choose hash table sizes sufficiently
 * large so that collisions trying to wait on pages are rare.
 * But in fact, the number of active page waitqueues on typical
 * systems is ridiculously low, less than 200. So this is even
 * conservative, even though it seems large.
 *
 * The constant PAGES_PER_WAITQUEUE specifies the ratio of pages to
 * waitqueues, i.e. the size of the waitq table given the number of pages.
 */
// 定义每 PAGES_PER_WAITQUEUE 个页框对应一个等待队列槽位
#define PAGES_PER_WAITQUEUE 256

#ifndef CONFIG_MEMORY_HOTPLUG
// 计算等待队列哈希表 (wait_table) 的条目数量 (非内存热插拔配置)
static inline unsigned long wait_table_hash_nr_entries(unsigned long pages)
{
	unsigned long size = 1;

	// 根据页面总数和 PAGES_PER_WAITQUEUE 的比率计算所需的基本大小
	pages /= PAGES_PER_WAITQUEUE;

	// 将 size 向上取整到大于或等于 pages 的最小的 2 的幂
	while (size < pages)
		size <<= 1;

	/*
	 * Once we have dozens or even hundreds of threads sleeping
	 * on IO we've got bigger problems than wait queue collision.
	 * Limit the size of the wait table to a reasonable size.
	 */
	// 限制等待队列哈希表的最大大小为 4096 (避免过大)
	size = min(size, 4096UL);

	// 确保最小大小为 4
	return max(size, 4UL);
}
#else
/*
 * A zone's size might be changed by hot-add, so it is not possible to determine
 * a suitable size for its wait_table. 	So we use the maximum size now.
 *
 * The max wait table size = 4096 x sizeof(wait_queue_head_t). 	ie:
 *
 * i386 (preemption config) 	: 4096 x 16 = 64Kbyte.
 * ia64, x86-64 (no preemption): 4096 x 20 = 80Kbyte.
 * ia64, x86-64 (preemption) 	: 4096 x 24 = 96Kbyte.
 *
 * The maximum entries are prepared when a zone's memory is (512K + 256) pages
 * or more by the traditional way. (See above). 	It equals:
 *
 * i386, x86-64, powerpc(4K page size) : = 	( 2G + 1M)byte.
 * ia64(16K page size) 	 	 	 	 	 : = 	( 8G + 4M)byte.
 * powerpc (64K page size) 	 	 	 : = 	(32G +16M)byte.
 */
// 内存热插拔配置下的等待队列哈希表条目数量：由于 zone 大小可能变化，直接使用最大值 4096
static inline unsigned long wait_table_hash_nr_entries(unsigned long pages)
{
	return 4096UL;
}
#endif

/*
 * This is an integer logarithm so that shifts can be used later
 * to extract the more random high bits from the multiplicative
 * hash function before the remainder is taken.
 */
// 计算等待队列哈希表大小的 log2 值 (即哈希位数的辅助函数)
static inline unsigned long wait_table_bits(unsigned long size)
{
	// size 必须是 2 的幂。ffz(~size) 找到 size 中第一个 0 位的位置，即 log2(size)
	return ffz(~size);
}

// 将 x 向上对齐到 sizeof(long) 的倍数
#define LONG_ALIGN(x) (((x)+(sizeof(long))-1)&~((sizeof(long))-1))

/*
 * Check if a pageblock contains reserved pages
 */
// 检查一个页块 (pageblock) 中是否包含保留 (Reserved) 页
static int pageblock_is_reserved(unsigned long start_pfn, unsigned long end_pfn)
{
	unsigned long pfn;

	// 遍历页块内的所有 PFN (Page Frame Number)
	for (pfn = start_pfn; pfn < end_pfn; pfn++) {
		// 如果 PFN 无效或对应的页设置了 PageReserved 标志
		if (!pfn_valid_within(pfn) || PageReserved(pfn_to_page(pfn)))
			return 1; // 包含保留页
	}
	return 0; // 不包含保留页
}

/*
 * Mark a number of pageblocks as MIGRATE_RESERVE. The number
 * of blocks reserved is based on min_wmark_pages(zone). The memory within
 * the reserve will tend to store contiguous free pages. Setting min_free_kbytes
 * higher will lead to a bigger reserve which will get freed as contiguous
 * blocks as reclaim kicks in
 */
// 设置区域 (zone) 的迁移保留块 (MIGRATE_RESERVE)
static void setup_zone_migrate_reserve(struct zone *zone)
{
	unsigned long start_pfn, pfn, end_pfn, block_end_pfn;
	struct page *page;
	unsigned long block_migratetype;
	int reserve; // 需要保留的页块数量

	/*
	 * Get the start pfn, end pfn and the number of blocks to reserve
	 * We have to be careful to be aligned to pageblock_nr_pages to
	 * make sure that we always check pfn_valid for the first page in
	 * the block.
	 */
	start_pfn = zone->zone_start_pfn;
	end_pfn = start_pfn + zone->spanned_pages;
	// 将起始 PFN 向上对齐到页块大小的边界
	start_pfn = roundup(start_pfn, pageblock_nr_pages);

	// 计算需要保留的页块数量。基于 min_wmark_pages (低水位页数)
	reserve = roundup(min_wmark_pages(zone), pageblock_nr_pages) >>
							pageblock_order;

	/*
	 * Reserve blocks are generally in place to help high-order atomic
	 * allocations that are short-lived. A min_free_kbytes value that
	 * would result in more than 2 reserve blocks for atomic allocations
	 * is assumed to be in place to help anti-fragmentation for the
	 * future allocation of hugepages at runtime.
	 */
	// 将保留页块数限制为最大 2 个。
	// (超过 2 个通常是为了运行时反碎片化或巨页分配，但这里为了原子分配只保留少量)
	reserve = min(2, reserve);

	// 遍历 zone 范围内的所有页块
	for (pfn = start_pfn; pfn < end_pfn; pfn += pageblock_nr_pages) {
		// 检查页块的起始 PFN 是否有效
		if (!pfn_valid(pfn))
			continue;
		page = pfn_to_page(pfn);

		/* Watch out for overlapping nodes */
		// 检查页块是否属于当前 zone 所在的 NUMA 节点
		if (page_to_nid(page) != zone_to_nid(zone))
			continue;

		// 获取当前页块的迁移类型
		block_migratetype = get_pageblock_migratetype(page);

		/* Only test what is necessary when the reserves are not met */
		// 如果尚未满足保留数量
		if (reserve > 0) {
			/*
			 * Blocks with reserved pages will never free, skip
			 * them.
			 */
			block_end_pfn = min(pfn + pageblock_nr_pages, end_pfn);
			// 检查页块是否包含永久保留页 (如果是，跳过)
			if (pageblock_is_reserved(pfn, block_end_pfn))
				continue;

			/* If this block is reserved, account for it */
			// 如果页块已经被标记为 MIGRATE_RESERVE，则计入保留数量
			if (block_migratetype == MIGRATE_RESERVE) {
				reserve--;
				continue;
			}

			/* Suitable for reserving if this block is movable */
			// 如果页块是 MIGRATE_MOVABLE 类型，则适合用于保留
			if (block_migratetype == MIGRATE_MOVABLE) {
				// 将其设置为 MIGRATE_RESERVE
				set_pageblock_migratetype(page,
								MIGRATE_RESERVE);
				// 将该页块中的空闲页移到 MIGRATE_RESERVE 的空闲链表中
				move_freepages_block(zone, page,
								MIGRATE_RESERVE);
				reserve--; // 保留数量减一
				continue;
			}
		}

		/*
		 * If the reserve is met and this is a previous reserved block,
		 * take it back
		 */
		// 如果保留数量已经满足 (reserve <= 0)，并且当前页块之前被保留
		if (block_migratetype == MIGRATE_RESERVE) {
			// 将其迁移类型改回 MIGRATE_MOVABLE (释放保留)
			set_pageblock_migratetype(page, MIGRATE_MOVABLE);
			// 将该页块中的空闲页移到 MIGRATE_MOVABLE 的空闲链表中
			move_freepages_block(zone, page, MIGRATE_MOVABLE);
		}
	}
}

/*
 * Initially all pages are reserved - free ones are freed
 * up by free_all_bootmem() once the early boot process is
 * done. Non-atomic initialization, single-pass.
 */
// 初始化内存区域 (zone) 内的 memmap (struct page 数组)
void __meminit memmap_init_zone(unsigned long size, int nid, unsigned long zone,
		unsigned long start_pfn, enum memmap_context context)
{
	struct page *page;
	unsigned long end_pfn = start_pfn + size;
	unsigned long pfn;
	struct zone *z;

	// 更新已初始化的最高 PFN
	if (highest_memmap_pfn < end_pfn - 1)
		highest_memmap_pfn = end_pfn - 1;

	z = &NODE_DATA(nid)->node_zones[zone];
	// 遍历要初始化的所有 PFN
	for (pfn = start_pfn; pfn < end_pfn; pfn++) {
		/*
		 * There can be holes in boot-time mem_map[]s
		 * handed to this function. 	They do not
		 * exist on hotplugged memory.
		 */
		// 如果是 MEMMAP_EARLY (启动时初始化)，需要跳过内存空洞或不属于当前节点的页
		if (context == MEMMAP_EARLY) {
			if (!early_pfn_valid(pfn))
				continue;
			if (!early_pfn_in_nid(pfn, nid))
				continue;
		}
		page = pfn_to_page(pfn);
		// 设置页的 NUMA 节点和区域链接
		set_page_links(page, zone, nid, pfn);
		mminit_verify_page_links(page, zone, nid, pfn);
		// 初始化页引用计数
		init_page_count(page);
		// 重置页映射计数
		reset_page_mapcount(page);
		// 设置页为保留状态
		SetPageReserved(page);
		/*
		 * Mark the block movable so that blocks are reserved for
		 * movable at startup. This will force kernel allocations
		 * to reserve their blocks rather than leaking throughout
		 * the address space during boot when many long-lived
		 * kernel allocations are made. Later some blocks near
		 * the start are marked MIGRATE_RESERVE by
		 * setup_zone_migrate_reserve()
		 *
		 * bitmap is created for zone's valid pfn range. but memmap
		 * can be created for invalid pages (for alignment)
		 * check here not to call set_pageblock_migratetype() against
		 * pfn out of zone.
		 */
		// 如果 PFN 处于 zone 的范围内且是页块的起始 PFN
		if ((z->zone_start_pfn <= pfn)
			&& (pfn < z->zone_start_pfn + z->spanned_pages)
			&& !(pfn & (pageblock_nr_pages - 1)))
			// 将页块的迁移类型设置为 MIGRATE_MOVABLE
			set_pageblock_migratetype(page, MIGRATE_MOVABLE);

		// 初始化 LRU 链表头
		INIT_LIST_HEAD(&page->lru);
#ifdef WANT_PAGE_VIRTUAL
		/* The shift won't overflow because ZONE_NORMAL is below 4G. */
		// 如果不是高端内存，设置页的内核虚拟地址
		if (!is_highmem_idx(zone))
			set_page_address(page, __va(pfn << PAGE_SHIFT));
#endif
	}
}

// 初始化区域 (zone) 的空闲列表 (free lists)
static void __meminit zone_init_free_lists(struct zone *zone)
{
	int order, t;
	// 遍历所有阶 (order) 和所有迁移类型 (migratetype)
	for_each_migratetype_order(order, t) {
		// 初始化空闲列表的链表头
		INIT_LIST_HEAD(&zone->free_area[order].free_list[t]);
		// 将空闲页数清零
		zone->free_area[order].nr_free = 0;
	}
}

#ifndef __HAVE_ARCH_MEMMAP_INIT
// 默认的 memmap 初始化宏，使用 MEMMAP_EARLY 上下文
#define memmap_init(size, nid, zone, start_pfn) \
	memmap_init_zone((size), (nid), (zone), (start_pfn), MEMMAP_EARLY)
#endif

// 计算区域 (zone) 的 per-cpu 页列表 (pageset) 的批处理 (batch) 大小
static int zone_batchsize(struct zone *zone)
{
#ifdef CONFIG_MMU
	int batch;

	/*
	 * The per-cpu-pages pools are set to around 1000th of the
	 * size of the zone. 	But no more than 1/2 of a meg.
	 *
	 * OK, so we don't know how big the cache is. 	So guess.
	 */
	// 批处理大小约为 zone 大小的 1/1024
	batch = zone->present_pages / 1024;
	// 限制批处理大小最大为 512KB
	if (batch * PAGE_SIZE > 512 * 1024)
		batch = (512 * 1024) / PAGE_SIZE;

	batch /= 4; 	/* We effectively *= 4 below */
	if (batch < 1)
		batch = 1;

	/*
	 * Clamp the batch to a 2^n - 1 value. Having a power
	 * of 2 value was found to be more likely to have
	 * suboptimal cache aliasing properties in some cases.
	 *
	 * For example if 2 tasks are alternately allocating
	 * batches of pages, one task can end up with a lot
	 * of pages of one half of the possible page colors
	 * and the other with pages of the other colors.
	 */
	// 将 batch 调整为 (2^n - 1) 的形式，以减少缓存别名 (cache aliasing) 问题
	batch = rounddown_pow_of_two(batch + batch/2) - 1;

	return batch;

#else
	/* The deferral and batching of frees should be suppressed under NOMMU
	 * conditions.
	 *
	 * The problem is that NOMMU needs to be able to allocate large chunks
	 * of contiguous memory as there's no hardware page translation to
	 * assemble apparent contiguous memory from discontiguous pages.
	 *
	 * Queueing large contiguous runs of pages for batching, however,
	 * causes the pages to actually be freed in smaller chunks. 	As there
	 * can be a significant delay between the individual batches being
	 * recycled, this leads to the once large chunks of space being
	 * fragmented and becoming unavailable for high-order allocations.
	 */
	// 在 NOMMU (无 MMU) 配置下，禁用批处理 (返回 0)，以避免碎片化，方便分配大块连续内存
	return 0;
#endif
}

// 设置 per-cpu 页集 (pageset) 的参数
static void setup_pageset(struct per_cpu_pageset *p, unsigned long batch)
{
	struct per_cpu_pages *pcp;
	int migratetype;

	// 清零整个 pageset 结构体
	memset(p, 0, sizeof(*p));

	pcp = &p->pcp;
	pcp->count = 0; // 当前列表中的页数
	pcp->high = 6 * batch; // 列表页数的高水位线
	pcp->batch = max(1UL, 1 * batch); // 每次批处理的页数 (一次性释放回伙伴系统)
	// 初始化所有迁移类型 (MIGRATE_PCPTYPES) 的 per-cpu 列表
	for (migratetype = 0; migratetype < MIGRATE_PCPTYPES; migratetype++)
		INIT_LIST_HEAD(&pcp->lists[migratetype]);
}
/*
 * setup_pagelist_highmark() sets the high water mark for hot per_cpu_pagelist
 * to the value high for the pageset p.
 */

// 设置每个CPU页列表（per_cpu_pagelist）的高水位线
static void setup_pagelist_highmark(struct per_cpu_pageset *p,
				unsigned long high)
{
	struct per_cpu_pages *pcp;

	pcp = &p->pcp;
	// 设置高水位线（high mark），当列表中的页数达到此值时，会批量释放页
	pcp->high = high;
	// 设置批量处理大小（batch size），用于释放或填充列表
	// 默认为 high/4，但至少为 1
	pcp->batch = max(1UL, high/4);
	// 如果 high/4 超过 PAGE_SHIFT * 8，则将 batch 设置为 PAGE_SHIFT * 8
	// PAGE_SHIFT * 8 通常是一个较大的值，用于限制最大批量大小
	if ((high/4) > (PAGE_SHIFT * 8))
		pcp->batch = PAGE_SHIFT * 8;
}

// 设置区域（zone）的每个CPU页集合（per_cpu_pageset）
static void setup_zone_pageset(struct zone *zone)
{
	int cpu;

	// 为该区域分配每个CPU页集合（per_cpu_pageset）的内存
	zone->pageset = alloc_percpu(struct per_cpu_pageset);

	// 遍历所有可能的CPU
	for_each_possible_cpu(cpu) {
		struct per_cpu_pageset *pcp = per_cpu_ptr(zone->pageset, cpu);

		// 设置每个CPU页集合的基本参数，使用区域的批量大小
		setup_pageset(pcp, zone_batchsize(zone));

		// 如果设置了 percpu_pagelist_fraction（每个CPU页列表分数），则计算并设置高水位线
		if (percpu_pagelist_fraction)
			setup_pagelist_highmark(pcp,
				(zone->present_pages /
					percpu_pagelist_fraction));
	}
}

/*
 * Allocate per cpu pagesets and initialize them.
 * Before this call only boot pagesets were available.
 */
// 初始化设置所有区域的每个CPU页集合
void __init setup_per_cpu_pageset(void)
{
	struct zone *zone;

	// 遍历所有已填充（即包含页）的区域
	for_each_populated_zone(zone)
		setup_zone_pageset(zone); // 为每个区域设置其每个CPU页集合
}

// 初始化区域（zone）的等待表（wait table），用于管理页等待队列
static noinline __init_refok
int zone_wait_table_init(struct zone *zone, unsigned long zone_size_pages)
{
	int i;
	struct pglist_data *pgdat = zone->zone_pgdat;
	size_t alloc_size;

	/*
	 * The per-page waitqueue mechanism uses hashed waitqueues
	 * per zone.
	 */
	// 计算等待表的哈希条目数
	zone->wait_table_hash_nr_entries =
		 wait_table_hash_nr_entries(zone_size_pages);
	// 计算等待表的位数（用于哈希）
	zone->wait_table_bits =
		wait_table_bits(zone->wait_table_hash_nr_entries);
	// 计算需要分配的内存大小
	alloc_size = zone->wait_table_hash_nr_entries
					* sizeof(wait_queue_head_t);

	// 如果 slab 分配器还不可用（早期启动阶段）
	if (!slab_is_available()) {
		// 使用 bootmem 分配器分配内存
		zone->wait_table = (wait_queue_head_t *)
			alloc_bootmem_node_nopanic(pgdat, alloc_size);
	} else {
		/*
		 * This case means that a zone whose size was 0 gets new memory
		 * via memory hot-add.
		 * But it may be the case that a new node was hot-added.  In
		 * this case vmalloc() will not be able to use this new node's
		 * memory - this wait_table must be initialized to use this new
		 * node itself as well.
		 * To use this new node's memory, further consideration will be
		 * necessary.
		 */
		// 如果 slab 可用（通常是运行时或热插拔内存），使用 vmalloc 分配
		// 注：此处注释提到热插拔内存，但使用了 vmalloc，可能存在限制（如 vmalloc 不一定能使用新热插拔的内存，这需要进一步考虑）
		zone->wait_table = vmalloc(alloc_size);
	}
	// 检查分配是否成功
	if (!zone->wait_table)
		return -ENOMEM; // 分配失败返回错误

	// 初始化等待表中的每个等待队列头
	for(i = 0; i < zone->wait_table_hash_nr_entries; ++i)
		init_waitqueue_head(zone->wait_table + i);

	return 0;
}

// 更新区域（zone）的每个CPU页集合（per_cpu_pageset）的参数（例如批量大小）
static int __zone_pcp_update(void *data)
{
	struct zone *zone = data;
	int cpu;
	// 获取区域新的批量大小
	unsigned long batch = zone_batchsize(zone), flags;

	// 遍历所有可能的CPU
	for_each_possible_cpu(cpu) {
		struct per_cpu_pageset *pset;
		struct per_cpu_pages *pcp;

		pset = per_cpu_ptr(zone->pageset, cpu);
		pcp = &pset->pcp;

		local_irq_save(flags); // 禁用本地中断
		// 批量释放当前每个CPU列表中的页，将其返回给区域
		free_pcppages_bulk(zone, pcp->count, pcp);
		// 使用新的批量大小重新设置每个CPU页集合
		setup_pageset(pset, batch);
		local_irq_restore(flags); // 恢复本地中断
	}
	return 0;
}

// 停止所有CPU运行（stop_machine），并在所有CPU上调用 __zone_pcp_update 来更新区域的每个CPU页集合
void zone_pcp_update(struct zone *zone)
{
	stop_machine(__zone_pcp_update, zone, NULL);
}

// 区域（zone）的每个CPU页集合（pcp）的初始化（早期启动阶段）
static __meminit void zone_pcp_init(struct zone *zone)
{
	/*
	 * per cpu subsystem is not up at this point. The following code
	 * relies on the ability of the linker to provide the
	 * offset of a (static) per cpu variable into the per cpu area.
	 */
	// 在 per-cpu 子系统尚未完全启动时，先使用静态的 boot_pageset
	zone->pageset = &boot_pageset;

	// 如果区域中有现存页（present_pages），则打印调试信息
	if (zone->present_pages)
		printk(KERN_DEBUG "  %s zone: %lu pages, LIFO batch:%u\n",
			zone->name, zone->present_pages,
						zone_batchsize(zone));
}

// 初始化当前为空的区域（zone），主要用于内存热插拔或早期启动阶段的区域设置
__meminit int init_currently_empty_zone(struct zone *zone,
					unsigned long zone_start_pfn,
					unsigned long size,
					enum memmap_context context)
{
	struct pglist_data *pgdat = zone->zone_pgdat;
	int ret;
	// 初始化区域的等待表
	ret = zone_wait_table_init(zone, size);
	if (ret)
		return ret;
	// 更新 pgdat 中区域的数量（此区域是该节点中的最后一个区域）
	pgdat->nr_zones = zone_idx(zone) + 1;

	// 设置区域的起始页帧号（pfn）
	zone->zone_start_pfn = zone_start_pfn;

	// 打印调试信息，显示区域的初始化范围
	mminit_dprintk(MMINIT_TRACE, "memmap_init",
			"Initialising map node %d zone %lu pfns %lu -> %lu\n",
			pgdat->node_id,
			(unsigned long)zone_idx(zone),
			zone_start_pfn, (zone_start_pfn + size));

	// 初始化区域的空闲列表（free lists），这是实际的页分配列表
	zone_init_free_lists(zone);

	return 0;
}

#ifdef CONFIG_HAVE_MEMBLOCK_NODE_MAP
#ifndef CONFIG_HAVE_ARCH_EARLY_PFN_TO_NID
/*
 * Required by SPARSEMEM. Given a PFN, return what node the PFN is on.
 * Architectures may implement their own version but if add_active_range()
 * was used and there are no special requirements, this is a convenient
 * alternative
 */
// 早期 PFN（页帧号）到 NID（节点 ID）的映射函数（默认实现）
// 遍历 memblock 记录的内存范围，查找 PFN 所属的节点
int __meminit __early_pfn_to_nid(unsigned long pfn)
{
	unsigned long start_pfn, end_pfn;
	int i, nid;

	// 遍历所有节点的内存范围
	for_each_mem_pfn_range(i, MAX_NUMNODES, &start_pfn, &end_pfn, &nid)
		// 如果 PFN 在当前范围内
		if (start_pfn <= pfn && pfn < end_pfn)
			return nid; // 返回节点 ID
	/* This is a memory hole */
	return -1; // 内存空洞，返回 -1
}
#endif /* CONFIG_HAVE_ARCH_EARLY_PFN_TO_NID */

// 早期 PFN 到 NID 的映射函数（对外接口）
int __meminit early_pfn_to_nid(unsigned long pfn)
{
	int nid;

	nid = __early_pfn_to_nid(pfn);
	if (nid >= 0)
		return nid;
	/* just returns 0 */
	// 如果是内存空洞（nid < 0），则默认返回节点 0
	return 0;
}

#ifdef CONFIG_NODES_SPAN_OTHER_NODES
// 检查 PFN 是否在指定的节点上
bool __meminit early_pfn_in_nid(unsigned long pfn, int node)
{
	int nid;

	nid = __early_pfn_to_nid(pfn);
	// 如果找到了节点 ID 并且它不等于指定的节点，则返回 false
	if (nid >= 0 && nid != node)
		return false;
	// 否则返回 true（包括 PFN 是内存空洞的情况，即 nid < 0）
	return true;
}
#endif

/**
 * free_bootmem_with_active_regions - Call free_bootmem_node for each active range
 * @nid: The node to free memory on. If MAX_NUMNODES, all nodes are freed.
 * @max_low_pfn: The highest PFN that will be passed to free_bootmem_node
 *
 * If an architecture guarantees that all ranges registered with
 * add_active_ranges() contain no holes and may be freed, this
 * this function may be used instead of calling free_bootmem() manually.
 */
// 释放 bootmem 中由 add_active_ranges 注册的活动区域内存
void __init free_bootmem_with_active_regions(int nid, unsigned long max_low_pfn)
{
	unsigned long start_pfn, end_pfn;
	int i, this_nid;

	// 遍历指定节点（或所有节点，如果 nid 为 MAX_NUMNODES）的内存范围
	for_each_mem_pfn_range(i, nid, &start_pfn, &end_pfn, &this_nid) {
		// 将范围限制在 max_low_pfn 以下
		start_pfn = min(start_pfn, max_low_pfn);
		end_pfn = min(end_pfn, max_low_pfn);

		// 如果起始 PFN 小于结束 PFN（即范围内有内存）
		if (start_pfn < end_pfn)
			// 调用 free_bootmem_node 释放内存
			free_bootmem_node(NODE_DATA(this_nid),
					  PFN_PHYS(start_pfn), // 起始物理地址
					  (end_pfn - start_pfn) << PAGE_SHIFT); // 内存大小
	}
}

/**
 * sparse_memory_present_with_active_regions - Call memory_present for each active range
 * @nid: The node to call memory_present for. If MAX_NUMNODES, all nodes will be used.
 *
 * If an architecture guarantees that all ranges registered with
 * add_active_ranges() contain no holes and may be freed, this
 * function may be used instead of calling memory_present() manually.
 */
// 报告由 add_active_ranges 注册的活动区域内存的存在性（用于稀疏内存模型）
void __init sparse_memory_present_with_active_regions(int nid)
{
	unsigned long start_pfn, end_pfn;
	int i, this_nid;

	// 遍历指定节点（或所有节点）的内存范围
	for_each_mem_pfn_range(i, nid, &start_pfn, &end_pfn, &this_nid)
		// 调用 memory_present 报告该范围内的内存存在
		memory_present(this_nid, start_pfn, end_pfn);
}

/**
 * get_pfn_range_for_nid - Return the start and end page frames for a node
 * @nid: The nid to return the range for. If MAX_NUMNODES, the min and max PFN are returned.
 * @start_pfn: Passed by reference. On return, it will have the node start_pfn.
 * @end_pfn: Passed by reference. On return, it will have the node end_pfn.
 *
 * It returns the start and end page frame of a node based on information
 * provided by an arch calling add_active_range(). If called for a node
 * with no available memory, a warning is printed and the start and end
 * PFNs will be 0.
 */
// 获取指定节点（nid）或所有节点（MAX_NUMNODES）的最小起始 PFN 和最大结束 PFN 范围
void __meminit get_pfn_range_for_nid(unsigned int nid,
					unsigned long *start_pfn, unsigned long *end_pfn)
{
	unsigned long this_start_pfn, this_end_pfn;
	int i;

	// 初始化起始 PFN 为最大值，结束 PFN 为 0
	*start_pfn = -1UL;
	*end_pfn = 0;

	// 遍历指定节点（或所有节点）的内存范围
	for_each_mem_pfn_range(i, nid, &this_start_pfn, &this_end_pfn, NULL) {
		// 更新最小起始 PFN
		*start_pfn = min(*start_pfn, this_start_pfn);
		// 更新最大结束 PFN
		*end_pfn = max(*end_pfn, this_end_pfn);
	}

	// 如果没有找到任何内存范围（start_pfn 仍然是 -1UL）
	if (*start_pfn == -1UL)
		*start_pfn = 0; // 将起始 PFN 设置为 0
}
/*
 * This finds a zone that can be used for ZONE_MOVABLE pages. The
 * assumption is made that zones within a node are ordered in monotonic
 * increasing memory addresses so that the "highest" populated zone is used
 */
// 找到一个可以用于 ZONE_MOVABLE 的区域索引。
// 假设同一节点内的区域是按内存地址单调递增排列的，因此使用“最高”的已填充区域作为可移动区域的边界。
static void __init find_usable_zone_for_movable(void)
{
	int zone_index;
	// 从最高的区域索引开始向下遍历
	for (zone_index = MAX_NR_ZONES - 1; zone_index >= 0; zone_index--) {
		// 跳过 ZONE_MOVABLE 自身（因为它的大小和位置待定）
		if (zone_index == ZONE_MOVABLE)
			continue;

		// 检查该区域是否有内存范围（最高可能 PFN > 最低可能 PFN）
		if (arch_zone_highest_possible_pfn[zone_index] >
				arch_zone_lowest_possible_pfn[zone_index])
			break; // 找到第一个有内存的最高区域，退出循环
	}

	// 确保找到一个可用的区域
	VM_BUG_ON(zone_index == -1);
	// 将该区域索引设置为 movable_zone 的边界
	movable_zone = zone_index;
}

/*
 * The zone ranges provided by the architecture do not include ZONE_MOVABLE
 * because it is sized independent of architecture. Unlike the other zones,
 * the starting point for ZONE_MOVABLE is not fixed. It may be different
 * in each node depending on the size of each node and how evenly kernelcore
 * is distributed. This helper function adjusts the zone ranges
 * provided by the architecture for a given node by using the end of the
 * highest usable zone for ZONE_MOVABLE. This preserves the assumption that
 * zones within a node are in order of monotonic increases memory addresses
 */
// 调整区域范围以适应 ZONE_MOVABLE。
// ZONE_MOVABLE 的大小和起始点是动态确定的，而不是由架构固定的。
static void __meminit adjust_zone_range_for_zone_movable(int nid,
					unsigned long zone_type,
					unsigned long node_start_pfn,
					unsigned long node_end_pfn,
					unsigned long *zone_start_pfn,
					unsigned long *zone_end_pfn)
{
	/* Only adjust if ZONE_MOVABLE is on this node */
	// 仅在该节点上有 ZONE_MOVABLE 内存时才进行调整（zone_movable_pfn[nid] 不为 0）
	if (zone_movable_pfn[nid]) {
		/* Size ZONE_MOVABLE */
		// 如果是 ZONE_MOVABLE 区域本身
		if (zone_type == ZONE_MOVABLE) {
			// 起始 PFN 设置为预先计算的 ZONE_MOVABLE 的起始点
			*zone_start_pfn = zone_movable_pfn[nid];
			// 结束 PFN 取节点结束 PFN 和架构定义的最高可能 PFN 的最小值
			*zone_end_pfn = min(node_end_pfn,
				arch_zone_highest_possible_pfn[movable_zone]);

		/* Adjust for ZONE_MOVABLE starting within this range */
		// 如果 ZONE_MOVABLE 的起始点落在当前区域范围内（即当前区域的一部分被 ZONE_MOVABLE 占用）
		} else if (*zone_start_pfn < zone_movable_pfn[nid] &&
				*zone_end_pfn > zone_movable_pfn[nid]) {
			// 将当前区域的结束 PFN 限制为 ZONE_MOVABLE 的起始点，从而将 ZONE_MOVABLE 排除在外
			*zone_end_pfn = zone_movable_pfn[nid];

		/* Check if this whole range is within ZONE_MOVABLE */
		// 如果整个当前区域范围都在 ZONE_MOVABLE 内部或之后
		} else if (*zone_start_pfn >= zone_movable_pfn[nid])
			// 将起始 PFN 设置为结束 PFN，使得区域大小为 0（即该区域被 ZONE_MOVABLE 完全覆盖或在 ZONE_MOVABLE 之前）
			*zone_start_pfn = *zone_end_pfn;
	}
}

/*
 * Return the number of pages a zone spans in a node, including holes
 * present_pages = zone_spanned_pages_in_node() - zone_absent_pages_in_node()
 */
// 计算一个区域在一个节点上跨越的页数（包括内存空洞）
static unsigned long __meminit zone_spanned_pages_in_node(int nid,
					unsigned long zone_type,
					unsigned long *ignored)
{
	unsigned long node_start_pfn, node_end_pfn;
	unsigned long zone_start_pfn, zone_end_pfn;

	/* Get the start and end of the node and zone */
	// 获取节点的 PFN 范围
	get_pfn_range_for_nid(nid, &node_start_pfn, &node_end_pfn);
	// 获取架构定义的区域 PFN 范围
	zone_start_pfn = arch_zone_lowest_possible_pfn[zone_type];
	zone_end_pfn = arch_zone_highest_possible_pfn[zone_type];
	// 调整区域范围以考虑 ZONE_MOVABLE
	adjust_zone_range_for_zone_movable(nid, zone_type,
				node_start_pfn, node_end_pfn,
				&zone_start_pfn, &zone_end_pfn);

	/* Check that this node has pages within the zone's required range */
	// 检查节点和区域范围是否重叠
	if (zone_end_pfn < node_start_pfn || zone_start_pfn > node_end_pfn)
		return 0; // 无重叠，跨越页数为 0

	/* Move the zone boundaries inside the node if necessary */
	// 将区域边界限制在节点边界内
	zone_end_pfn = min(zone_end_pfn, node_end_pfn);
	zone_start_pfn = max(zone_start_pfn, node_start_pfn);

	/* Return the spanned pages */
	// 返回跨越的页数
	return zone_end_pfn - zone_start_pfn;
}

/*
 * Return the number of holes in a range on a node. If nid is MAX_NUMNODES,
 * then all holes in the requested range will be accounted for.
 */
// 计算一个范围（range_start_pfn 到 range_end_pfn）内内存空洞（absent pages）的页数
unsigned long __meminit __absent_pages_in_range(int nid,
				unsigned long range_start_pfn,
				unsigned long range_end_pfn)
{
	// 假设全部是空洞
	unsigned long nr_absent = range_end_pfn - range_start_pfn;
	unsigned long start_pfn, end_pfn;
	int i;

	// 遍历指定节点（或所有节点）的实际内存范围
	for_each_mem_pfn_range(i, nid, &start_pfn, &end_pfn, NULL) {
		// 将实际内存范围限制在查询范围内
		start_pfn = clamp(start_pfn, range_start_pfn, range_end_pfn);
		end_pfn = clamp(end_pfn, range_start_pfn, range_end_pfn);
		// 从总空洞数中减去实际存在的页数
		nr_absent -= end_pfn - start_pfn;
	}
	// 剩下的就是空洞中的页数
	return nr_absent;
}

/**
 * absent_pages_in_range - Return number of page frames in holes within a range
 * @start_pfn: The start PFN to start searching for holes
 * @end_pfn: The end PFN to stop searching for holes
 *
 * It returns the number of pages frames in memory holes within a range.
 */
// 对外接口：计算指定 PFN 范围内的内存空洞页数（针对所有节点）
unsigned long __init absent_pages_in_range(unsigned long start_pfn,
					unsigned long end_pfn)
{
	// 使用 MAX_NUMNODES 表示查询所有节点
	return __absent_pages_in_range(MAX_NUMNODES, start_pfn, end_pfn);
}

/* Return the number of page frames in holes in a zone on a node */
// 计算一个区域在一个节点上的内存空洞页数
static unsigned long __meminit zone_absent_pages_in_node(int nid,
					unsigned long zone_type,
					unsigned long *ignored)
{
	// 获取架构定义的区域的 PFN 范围
	unsigned long zone_low = arch_zone_lowest_possible_pfn[zone_type];
	unsigned long zone_high = arch_zone_highest_possible_pfn[zone_type];
	unsigned long node_start_pfn, node_end_pfn;
	unsigned long zone_start_pfn, zone_end_pfn;

	// 获取节点的 PFN 范围
	get_pfn_range_for_nid(nid, &node_start_pfn, &node_end_pfn);
	// 将节点范围限制在区域的可能范围内
	zone_start_pfn = clamp(node_start_pfn, zone_low, zone_high);
	zone_end_pfn = clamp(node_end_pfn, zone_low, zone_high);

	// 调整区域范围以考虑 ZONE_MOVABLE
	adjust_zone_range_for_zone_movable(nid, zone_type,
				node_start_pfn, node_end_pfn,
				&zone_start_pfn, &zone_end_pfn);
	// 计算最终区域范围内的空洞页数
	return __absent_pages_in_range(nid, zone_start_pfn, zone_end_pfn);
}

#else /* CONFIG_HAVE_MEMBLOCK_NODE_MAP */
// 如果未启用 CONFIG_HAVE_MEMBLOCK_NODE_MAP（即没有 memblock 节点映射）

// 计算一个区域在一个节点上跨越的页数（直接使用 zones_size 数组）
static inline unsigned long __meminit zone_spanned_pages_in_node(int nid,
					unsigned long zone_type,
					unsigned long *zones_size)
{
	return zones_size[zone_type];
}

// 计算一个区域在一个节点上的内存空洞页数（直接使用 zholes_size 数组）
static inline unsigned long __meminit zone_absent_pages_in_node(int nid,
						unsigned long zone_type,
						unsigned long *zholes_size)
{
	if (!zholes_size)
		return 0;

	return zholes_size[zone_type];
}

#endif /* CONFIG_HAVE_MEMBLOCK_NODE_MAP */

// 计算一个节点（pgdat）的总页数（跨越页数和实际存在页数）
static void __meminit calculate_node_totalpages(struct pglist_data *pgdat,
		unsigned long *zones_size, unsigned long *zholes_size)
{
	unsigned long realtotalpages, totalpages = 0;
	enum zone_type i;

	// 计算总跨越页数（包括空洞）
	for (i = 0; i < MAX_NR_ZONES; i++)
		totalpages += zone_spanned_pages_in_node(pgdat->node_id, i,
							 zones_size);
	pgdat->node_spanned_pages = totalpages; // 设置节点总跨越页数

	realtotalpages = totalpages;
	// 计算总空洞页数，并从跨越页数中减去
	for (i = 0; i < MAX_NR_ZONES; i++)
		realtotalpages -=
			zone_absent_pages_in_node(pgdat->node_id, i,
							 zholes_size);
	pgdat->node_present_pages = realtotalpages; // 设置节点实际存在页数
	// 打印调试信息
	printk(KERN_DEBUG "On node %d totalpages: %lu\n", pgdat->node_id,
							 realtotalpages);
}

#ifndef CONFIG_SPARSEMEM
/*
 * Calculate the size of the zone->blockflags rounded to an unsigned long
 * Start by making sure zonesize is a multiple of pageblock_order by rounding
 * up. Then use 1 NR_PAGEBLOCK_BITS worth of bits per pageblock, finally
 * round what is now in bits to nearest long in bits, then return it in
 * bytes.
 */
// 计算 pageblock_flags 数组（usemap）所需的大小（字节），用于非稀疏内存模型
static unsigned long __init usemap_size(unsigned long zone_start_pfn, unsigned long zonesize)
{
	unsigned long usemapsize;

	// 调整 zonesize 使其从对齐的 PFN 开始计算
	zonesize += zone_start_pfn & (pageblock_nr_pages-1);
	// 向上取整到 pageblock_nr_pages 的倍数
	usemapsize = roundup(zonesize, pageblock_nr_pages);
	// 转换为页块的数量
	usemapsize = usemapsize >> pageblock_order;
	// 每页块需要 NR_PAGEBLOCK_BITS 位
	usemapsize *= NR_PAGEBLOCK_BITS;
	// 向上取整到 unsigned long 的倍数（以位为单位）
	usemapsize = roundup(usemapsize, 8 * sizeof(unsigned long));

	// 返回字节数
	return usemapsize / 8;
}

// 设置区域的 pageblock_flags 数组（usemap）
static void __init setup_usemap(struct pglist_data *pgdat,
				struct zone *zone,
				unsigned long zone_start_pfn,
				unsigned long zonesize)
{
	unsigned long usemapsize = usemap_size(zone_start_pfn, zonesize);
	zone->pageblock_flags = NULL;
	// 如果需要 usemap
	if (usemapsize)
		// 使用 bootmem 分配器分配内存
		zone->pageblock_flags = alloc_bootmem_node_nopanic(pgdat,
								   usemapsize);
}
#else
// 稀疏内存模型下，usemap 是通过其他方式处理的，此处为空实现
static inline void setup_usemap(struct pglist_data *pgdat, struct zone *zone,
				unsigned long zone_start_pfn, unsigned long zonesize) {}
#endif /* CONFIG_SPARSEMEM */

#ifdef CONFIG_HUGETLB_PAGE_SIZE_VARIABLE

/* Initialise the number of pages represented by NR_PAGEBLOCK_BITS */
// 初始化页块大小（pageblock_order）
void __init set_pageblock_order(void)
{
	unsigned int order;

	/* Check that pageblock_nr_pages has not already been setup */
	if (pageblock_order)
		return;

	// 如果巨页大小大于标准页大小
	if (HPAGE_SHIFT > PAGE_SHIFT)
		order = HUGETLB_PAGE_ORDER; // 使用巨页的阶作为页块阶
	else
		order = MAX_ORDER - 1; // 否则使用最大分配阶减一

	/*
	 * Assume the largest contiguous order of interest is a huge page.
	 * This value may be variable depending on boot parameters on IA64 and
	 * powerpc.
	 */
	// 将页块阶设置为计算出的阶
	pageblock_order = order;
}
#else /* CONFIG_HUGETLB_PAGE_SIZE_VARIABLE */

/*
 * When CONFIG_HUGETLB_PAGE_SIZE_VARIABLE is not set, set_pageblock_order()
 * is unused as pageblock_order is set at compile-time. See
 * include/linux/pageblock-flags.h for the values of pageblock_order based on
 * the kernel config
 */
// 如果巨页大小不可变，则 pageblock_order 在编译时确定，此函数为空
void __init set_pageblock_order(void)
{
}

#endif /* CONFIG_HUGETLB_PAGE_SIZE_VARIABLE */

/*
 * Set up the zone data structures:
 * - mark all pages reserved
 * - mark all memory queues empty
 * - clear the memory bitmaps
 */
// 核心函数：初始化一个节点（pgdat）内的所有区域（zone）的数据结构
static void __paginginit free_area_init_core(struct pglist_data *pgdat,
		unsigned long *zones_size, unsigned long *zholes_size)
{
	enum zone_type j;
	int nid = pgdat->node_id;
	unsigned long zone_start_pfn = pgdat->node_start_pfn;
	int ret;

	// 初始化节点（pgdat）相关的结构
	pgdat_resize_init(pgdat);
	pgdat->nr_zones = 0; // 区域数量将在循环中递增
	init_waitqueue_head(&pgdat->kswapd_wait); // 初始化 kswapd 等待队列
	pgdat->kswapd_max_order = 0;
	pgdat_page_cgroup_init(pgdat);

	// 遍历所有区域类型
	for (j = 0; j < MAX_NR_ZONES; j++) {
		struct zone *zone = pgdat->node_zones + j;
		unsigned long size, realsize, memmap_pages;
		enum lru_list lru;

		// 计算区域的跨越页数（包括空洞）
		size = zone_spanned_pages_in_node(nid, j, zones_size);
		// 计算区域的实际存在页数（减去空洞）
		realsize = size - zone_absent_pages_in_node(nid, j,
							 zholes_size);

		/*
		 * Adjust realsize so that it accounts for how much memory
		 * is used by this zone for memmap. This affects the watermark
		 * and per-cpu initialisations
		 */
		// 计算 memmap (struct page 数组) 占用的页数
		memmap_pages =
			PAGE_ALIGN(size * sizeof(struct page)) >> PAGE_SHIFT;
		// 从实际存在页数中减去 memmap 占用的页数
		if (realsize >= memmap_pages) {
			realsize -= memmap_pages;
			if (memmap_pages)
				printk(KERN_DEBUG
						"  %s zone: %lu pages used for memmap\n",
						zone_names[j], memmap_pages);
		} else
			// 警告：memmap 占用的页数超过了实际存在页数
			printk(KERN_WARNING
				"  %s zone: %lu pages exceeds realsize %lu\n",
				zone_names[j], memmap_pages, realsize);

		/* Account for reserved pages */
		// 如果是第一个区域（通常是 ZONE_DMA），减去保留页数
		if (j == 0 && realsize > dma_reserve) {
			realsize -= dma_reserve;
			printk(KERN_DEBUG "  %s zone: %lu pages reserved\n",
					 zone_names[0], dma_reserve);
		}

		// 累加总页数统计
		if (!is_highmem_idx(j))
			nr_kernel_pages += realsize; // 统计内核可直接映射的页
		nr_all_pages += realsize; // 统计所有页

		// 设置区域的基本信息
		zone->spanned_pages = size; // 跨越页数
		zone->present_pages = realsize; // 实际存在页数
#ifdef CONFIG_NUMA
		zone->node = nid;
		// 计算最小未映射页数和最小 slab 页数（基于 sysctl 参数）
		zone->min_unmapped_pages = (realsize*sysctl_min_unmapped_ratio)
							/ 100;
		zone->min_slab_pages = (realsize * sysctl_min_slab_ratio) / 100;
#endif
		zone->name = zone_names[j];
		spin_lock_init(&zone->lock); // 初始化区域锁
		spin_lock_init(&zone->lru_lock); // 初始化 LRU 锁
		zone_seqlock_init(zone); // 初始化 seqlock
		zone->zone_pgdat = pgdat; // 指向所属节点

		zone_pcp_init(zone); // 初始化 per-cpu 页集合
		for_each_lru(lru)
			INIT_LIST_HEAD(&zone->lruvec.lists[lru]); // 初始化 LRU 列表
		// 清零 reclaim 统计信息
		zone->reclaim_stat.recent_rotated[0] = 0;
		zone->reclaim_stat.recent_rotated[1] = 0;
		zone->reclaim_stat.recent_scanned[0] = 0;
		zone->reclaim_stat.recent_scanned[1] = 0;
		zap_zone_vm_stats(zone);
		zone->flags = 0;
		if (!size) // 如果区域没有跨越页，则跳过后续初始化
			continue;

		set_pageblock_order(); // 设置 pageblock_order（如果未设置）
		setup_usemap(pgdat, zone, zone_start_pfn, size); // 设置 pageblock_flags (usemap)
		// 初始化区域的空闲列表（free lists）和等待表
		ret = init_currently_empty_zone(zone, zone_start_pfn,
							 size, MEMMAP_EARLY);
		BUG_ON(ret); // 如果初始化失败，系统出错
		// 初始化页结构（struct page）数组 memmap
		memmap_init(size, nid, j, zone_start_pfn);
		// 更新下一个区域的起始 PFN
		zone_start_pfn += size;
	}
}

// 分配节点的 struct page 数组（node_mem_map）
static void __init_refok alloc_node_mem_map(struct pglist_data *pgdat)
{
	/* Skip empty nodes */
	if (!pgdat->node_spanned_pages)
		return; // 跳过没有页的节点

#ifdef CONFIG_FLAT_NODE_MEM_MAP
	/* ia64 gets its own node_mem_map, before this, without bootmem */
	if (!pgdat->node_mem_map) { // 如果 node_mem_map 尚未分配
		unsigned long size, start, end;
		struct page *map;

		/*
		 * The zone's endpoints aren't required to be MAX_ORDER
		 * aligned but the node_mem_map endpoints must be in order
		 * for the buddy allocator to function correctly.
		 */
		// 确保 node_mem_map 的起点和终点对齐到 MAX_ORDER_NR_PAGES
		start = pgdat->node_start_pfn & ~(MAX_ORDER_NR_PAGES - 1); // 向下对齐
		end = pgdat->node_start_pfn + pgdat->node_spanned_pages;
		end = ALIGN(end, MAX_ORDER_NR_PAGES); // 向上对齐
		size = 	(end - start) * sizeof(struct page); // 计算所需内存大小

		// 尝试使用 alloc_remap 分配（通常用于 numa/sparsemem）
		map = alloc_remap(pgdat->node_id, size);
		// 如果失败，则使用 bootmem 分配器
		if (!map)
			map = alloc_bootmem_node_nopanic(pgdat, size);
		// 设置 node_mem_map 指针，使其指向节点内存对应的 struct page 数组的起始位置
		pgdat->node_mem_map = map + (pgdat->node_start_pfn - start);
	}
#ifndef CONFIG_NEED_MULTIPLE_NODES
	/*
	 * With no DISCONTIG, the global mem_map is just set as node 0's
	 */
	// 如果不是多节点系统，全局 mem_map 指向 node 0 的 node_mem_map
	if (pgdat == NODE_DATA(0)) {
		mem_map = NODE_DATA(0)->node_mem_map;
#ifdef CONFIG_HAVE_MEMBLOCK_NODE_MAP
		// 如果 PFN 不等于 ARCH_PFN_OFFSET，进行调整
		if (page_to_pfn(mem_map) != pgdat->node_start_pfn)
			mem_map -= (pgdat->node_start_pfn - ARCH_PFN_OFFSET);
#endif /* CONFIG_HAVE_MEMBLOCK_NODE_MAP */
	}
#endif
#endif /* CONFIG_FLAT_NODE_MEM_MAP */
}

// 初始化节点（nid）的空闲区（free area）管理结构
void __paginginit free_area_init_node(int nid, unsigned long *zones_size,
		unsigned long node_start_pfn, unsigned long *zholes_size)
{
	pg_data_t *pgdat = NODE_DATA(nid); // 获取节点数据结构

	pgdat->node_id = nid;
	pgdat->node_start_pfn = node_start_pfn;
	// 计算节点的总页数
	calculate_node_totalpages(pgdat, zones_size, zholes_size);

	// 分配节点的 struct page 数组
	alloc_node_mem_map(pgdat);
#ifdef CONFIG_FLAT_NODE_MEM_MAP
	// 打印调试信息
	printk(KERN_DEBUG "free_area_init_node: node %d, pgdat %08lx, node_mem_map %08lx\n",
		nid, (unsigned long)pgdat,
		(unsigned long)pgdat->node_mem_map);
#endif

	// 初始化节点中所有区域的核心数据结构
	free_area_init_core(pgdat, zones_size, zholes_size);
}

#ifdef CONFIG_HAVE_MEMBLOCK_NODE_MAP

#if MAX_NUMNODES > 1
/*
 * Figure out the number of possible node ids.
 */
// 确定系统可能的最大节点 ID 数量（nr_node_ids）
static void __init setup_nr_node_ids(void)
{
	unsigned int node;
	unsigned int highest = 0;

	// 遍历 node_possible_map 中所有可能的节点
	for_each_node_mask(node, node_possible_map)
		highest = node; // 找到最大的节点 ID
	// nr_node_ids 等于最大节点 ID 加 1
	nr_node_ids = highest + 1;
}
#else
// 单节点系统，此函数为空实现
static inline void setup_nr_node_ids(void)
{
}
#endif
/**
 * node_map_pfn_alignment - determine the maximum internode alignment
 *
 * This function should be called after node map is populated and sorted.
 * It calculates the maximum power of two alignment which can distinguish
 * all the nodes.
 *
 * For example, if all nodes are 1GiB and aligned to 1GiB, the return value
 * would indicate 1GiB alignment with (1 << (30 - PAGE_SHIFT)).  If the
 * nodes are shifted by 256MiB, 256MiB.  Note that if only the last node is
 * shifted, 1GiB is enough and this function will indicate so.
 *
 * This is used to test whether pfn -> nid mapping of the chosen memory
 * model has fine enough granularity to avoid incorrect mapping for the
 * populated node map.
 *
 * Returns the determined alignment in pfn's.  0 if there is no alignment
 * requirement (single node).
 */
// 确定节点之间最大的 PFN 对齐值（用于检查内存模型的 PFN 到 NID 映射的粒度是否足够）
unsigned long __init node_map_pfn_alignment(void)
{
	unsigned long accl_mask = 0, last_end = 0; // accl_mask: 累积的掩码，last_end: 上一个范围的结束 PFN
	unsigned long start, end, mask;
	int last_nid = -1; // 上一个范围的节点 ID
	int i, nid;

	// 遍历 memblock 记录的所有内存 PFN 范围
	for_each_mem_pfn_range(i, MAX_NUMNODES, &start, &end, &nid) {
		// 如果这是第一个范围，或者它属于与上一个范围相同的节点
		if (!start || last_nid < 0 || last_nid == nid) {
			last_nid = nid;
			last_end = end;
			continue;
		}

		/*
		 * Start with a mask granular enough to pin-point to the
		 * start pfn and tick off bits one-by-one until it becomes
		 * too coarse to separate the current node from the last.
		 */
		// mask 初始化：从足以匹配 start PFN 的对齐掩码开始
		// __ffs(start) 找到 start 中最低有效位的索引，(1 << __ffs(start)) - 1 得到一个低位全为 1 的掩码
		// ~ 得到一个高位全为 1 的掩码，用于对齐
		mask = ~((1 << __ffs(start)) - 1);
		// 循环：将 mask 向左移位（即减小粒度/增加对齐大小），直到它不再能区分前一个范围的结束和当前范围的开始
		while (mask && last_end <= (start & (mask << 1)))
			mask <<= 1;

		/* accumulate all internode masks */
		// 累积所有节点间的掩码（即所有需要区分的对齐位）
		accl_mask |= mask;
	}

	/* convert mask to number of pages */
	// 将最终的累积掩码转换为页数（PFN 对齐值）。
	// accl_mask 标记了所有需要区分节点的 PFN 位。
	// ~accl_mask + 1 即为最小的、能够区分所有节点的 PFN 对齐值。
	return ~accl_mask + 1;
}

/* Find the lowest pfn for a node */
// 找到一个节点的最小起始 PFN
static unsigned long __init find_min_pfn_for_node(int nid)
{
	unsigned long min_pfn = ULONG_MAX; // 初始化为最大值
	unsigned long start_pfn;
	int i;

	// 遍历指定节点（nid）的所有内存范围
	for_each_mem_pfn_range(i, nid, &start_pfn, NULL, NULL)
		min_pfn = min(min_pfn, start_pfn); // 找到最小的起始 PFN

	if (min_pfn == ULONG_MAX) {
		// 如果未找到内存范围
		printk(KERN_WARNING
			"Could not find start_pfn for node %d\n", nid);
		return 0;
	}

	return min_pfn;
}

/**
 * find_min_pfn_with_active_regions - Find the minimum PFN registered
 *
 * It returns the minimum PFN based on information provided via
 * add_active_range().
 */
// 查找通过 add_active_range() 注册的所有活动区域中的最小 PFN
unsigned long __init find_min_pfn_with_active_regions(void)
{
	// 使用 MAX_NUMNODES 查找所有节点中的最小 PFN
	return find_min_pfn_for_node(MAX_NUMNODES);
}

/*
 * early_calculate_totalpages()
 * Sum pages in active regions for movable zone.
 * Populate N_HIGH_MEMORY for calculating usable_nodes.
 */
// 早期计算总页数，并标记拥有内存的节点状态为 N_HIGH_MEMORY
static unsigned long __init early_calculate_totalpages(void)
{
	unsigned long totalpages = 0;
	unsigned long start_pfn, end_pfn;
	int i, nid;

	// 遍历所有内存范围
	for_each_mem_pfn_range(i, MAX_NUMNODES, &start_pfn, &end_pfn, &nid) {
		unsigned long pages = end_pfn - start_pfn;

		totalpages += pages; // 累加总页数
		if (pages)
			node_set_state(nid, N_HIGH_MEMORY); // 标记该节点拥有内存
	}
	return totalpages;
}

/*
 * Find the PFN the Movable zone begins in each node. Kernel memory
 * is spread evenly between nodes as long as the nodes have enough
 * memory. When they don't, some nodes will have more kernelcore than
 * others
 */
// 确定每个节点上 ZONE_MOVABLE 的起始 PFN
static void __init find_zone_movable_pfns_for_nodes(void)
{
	int i, nid;
	unsigned long usable_startpfn;
	unsigned long kernelcore_node, kernelcore_remaining;
	/* save the state before borrow the nodemask */
	nodemask_t saved_node_state = node_states[N_HIGH_MEMORY]; // 保存当前 N_HIGH_MEMORY 节点状态
	unsigned long totalpages = early_calculate_totalpages(); // 获取总页数并标记有内存的节点
	int usable_nodes = nodes_weight(node_states[N_HIGH_MEMORY]); // 统计有内存的节点数量

	/*
	 * If movablecore was specified, calculate what size of
	 * kernelcore that corresponds so that memory usable for
	 * any allocation type is evenly spread. If both kernelcore
	 * and movablecore are specified, then the value of kernelcore
	 * will be used for required_kernelcore if it's greater than
	 * what movablecore would have allowed.
	 */
	// 如果指定了 movablecore=size
	if (required_movablecore) {
		unsigned long corepages;

		/*
		 * Round-up so that ZONE_MOVABLE is at least as large as what
		 * was requested by the user
		 */
		// 将 movablecore 向上取整到 MAX_ORDER_NR_PAGES 对齐
		required_movablecore =
			roundup(required_movablecore, MAX_ORDER_NR_PAGES);
		// 计算内核核心区所需的页数：总页数 - 可移动区页数
		corepages = totalpages - required_movablecore;

		// required_kernelcore 取用户指定的 kernelcore 和 corepages 中的较大值
		required_kernelcore = max(required_kernelcore, corepages);
	}

	/* If kernelcore was not specified, there is no ZONE_MOVABLE */
	if (!required_kernelcore)
		goto out; // 如果不需要内核核心区，则没有 ZONE_MOVABLE

	/* usable_startpfn is the lowest possible pfn ZONE_MOVABLE can be at */
	// 找到 ZONE_MOVABLE 可以开始的最低 PFN
	find_usable_zone_for_movable();
	usable_startpfn = arch_zone_lowest_possible_pfn[movable_zone];

restart:
	/* Spread kernelcore memory as evenly as possible throughout nodes */
	// 计算每个节点应分配的内核核心页数
	kernelcore_node = required_kernelcore / usable_nodes;
	// 遍历所有拥有内存的节点
	for_each_node_state(nid, N_HIGH_MEMORY) {
		unsigned long start_pfn, end_pfn;

		/*
		 * Recalculate kernelcore_node if the division per node
		 * now exceeds what is necessary to satisfy the requested
		 * amount of memory for the kernel
		 */
		// 重新计算每个节点所需的内核核心页数，确保不超过总剩余所需量
		if (required_kernelcore < kernelcore_node)
			kernelcore_node = required_kernelcore / usable_nodes;

		/*
		 * As the map is walked, we track how much memory is usable
		 * by the kernel using kernelcore_remaining. When it is
		 * 0, the rest of the node is usable by ZONE_MOVABLE
		 */
		// 节点上剩余的内核核心页数
		kernelcore_remaining = kernelcore_node;

		/* Go through each range of PFNs within this node */
		// 遍历该节点的所有内存 PFN 范围
		for_each_mem_pfn_range(i, nid, &start_pfn, &end_pfn, NULL) {
			unsigned long size_pages;

			// 将起始 PFN 设置为当前节点 ZONE_MOVABLE 的起始 PFN（初始为 0，防止重复计算）
			start_pfn = max(start_pfn, zone_movable_pfn[nid]);
			if (start_pfn >= end_pfn)
				continue; // 如果范围无效，跳过

			/* Account for what is only usable for kernelcore */
			// 如果当前范围的起始 PFN 低于 ZONE_MOVABLE 的最低可能 PFN (usable_startpfn)
			if (start_pfn < usable_startpfn) {
				unsigned long kernel_pages;
				// 计算这部分只能用于内核核心区的页数
				kernel_pages = min(end_pfn, usable_startpfn)
							 - start_pfn;

				// 从该节点和总所需量中减去已分配的内核页数
				kernelcore_remaining -= min(kernel_pages,
								kernelcore_remaining);
				required_kernelcore -= min(kernel_pages,
								required_kernelcore);

				/* Continue if range is now fully accounted */
				// 如果当前内存范围完全在 usable_startpfn 以下
				if (end_pfn <= usable_startpfn) {

					/*
					 * Push zone_movable_pfn to the end so
					 * that if we have to rebalance
					 * kernelcore across nodes, we will
					 * not double account here
					 */
					// 将 zone_movable_pfn 推到范围末尾，避免重复计算
					zone_movable_pfn[nid] = end_pfn;
					continue;
				}
				// 更新起始 PFN 到 usable_startpfn，处理剩下的可移动范围内的页
				start_pfn = usable_startpfn;
			}

			/*
			 * The usable PFN range for ZONE_MOVABLE is from
			 * start_pfn->end_pfn. Calculate size_pages as the
			 * number of pages used as kernelcore
			 */
			// 计算当前范围内的页数
			size_pages = end_pfn - start_pfn;
			// 将 size_pages 限制为节点上剩余所需的内核核心页数
			if (size_pages > kernelcore_remaining)
				size_pages = kernelcore_remaining;
			// 确定 ZONE_MOVABLE 的起始 PFN：在当前范围的起始 PFN 加上分配给内核核心区的页数
			zone_movable_pfn[nid] = start_pfn + size_pages;

			/*
			 * Some kernelcore has been met, update counts and
			 * break if the kernelcore for this node has been
			 * satisified
			 */
			// 更新总所需内核核心页数
			required_kernelcore -= min(required_kernelcore,
								 size_pages);
			// 更新节点剩余所需内核核心页数
			kernelcore_remaining -= size_pages;
			// 如果该节点所需的内核核心页数已满足，则跳出循环，处理下一个节点
			if (!kernelcore_remaining)
				break;
		}
	}

	/*
	 * If there is still required_kernelcore, we do another pass with one
	 * less node in the count. This will push zone_movable_pfn[nid] further
	 * along on the nodes that still have memory until kernelcore is
	 * satisified
	 */
	// 如果仍有未满足的内核核心页数，减少可用节点数，重新分配
	usable_nodes--;
	if (usable_nodes && required_kernelcore > usable_nodes)
		goto restart;

	/* Align start of ZONE_MOVABLE on all nids to MAX_ORDER_NR_PAGES */
	// 对齐所有节点的 ZONE_MOVABLE 起始 PFN 到 MAX_ORDER_NR_PAGES
	for (nid = 0; nid < MAX_NUMNODES; nid++)
		zone_movable_pfn[nid] =
			roundup(zone_movable_pfn[nid], MAX_ORDER_NR_PAGES);

out:
	/* restore the node_state */
	// 恢复 N_HIGH_MEMORY 节点状态
	node_states[N_HIGH_MEMORY] = saved_node_state;
}

/* Any regular memory on that node ? */
// 检查给定节点上是否存在常规（可直接映射）内存 (ZONE_DMA, ZONE_NORMAL)
static void check_for_regular_memory(pg_data_t *pgdat)
{
#ifdef CONFIG_HIGHMEM
	enum zone_type zone_type;

	// 遍历 ZONE_DMA 到 ZONE_NORMAL 区域
	for (zone_type = 0; zone_type <= ZONE_NORMAL; zone_type++) {
		struct zone *zone = &pgdat->node_zones[zone_type];
		if (zone->present_pages) { // 如果区域有实际存在的页
			// 标记节点状态为 N_NORMAL_MEMORY
			node_set_state(zone_to_nid(zone), N_NORMAL_MEMORY);
			break;
		}
	}
#endif
}

/**
 * free_area_init_nodes - Initialise all pg_data_t and zone data
 * @max_zone_pfn: an array of max PFNs for each zone
 *
 * This will call free_area_init_node() for each active node in the system.
 * Using the page ranges provided by add_active_range(), the size of each
 * zone in each node and their holes is calculated. If the maximum PFN
 * between two adjacent zones match, it is assumed that the zone is empty.
 * For example, if arch_max_dma_pfn == arch_max_dma32_pfn, it is assumed
 * that arch_max_dma32_pfn has no pages. It is also assumed that a zone
 * starts where the previous one ended. For example, ZONE_DMA32 starts
 * at arch_max_dma_pfn.
 */
// 初始化所有 pg_data_t 和区域数据结构
void __init free_area_init_nodes(unsigned long *max_zone_pfn)
{
	unsigned long start_pfn, end_pfn;
	int i, nid;

	/* Record where the zone boundaries are */
	// 清零架构区域边界数组
	memset(arch_zone_lowest_possible_pfn, 0,
			sizeof(arch_zone_lowest_possible_pfn));
	memset(arch_zone_highest_possible_pfn, 0,
			sizeof(arch_zone_highest_possible_pfn));

	// 找到所有活动区域中的最小起始 PFN
	start_pfn = find_min_pfn_with_active_regions();

	// 确定非 ZONE_MOVABLE 区域的 PFN 范围（基于架构提供的最大 PFN 数组）
	for (i = 0; i < MAX_NR_ZONES; i++) {
		if (i == ZONE_MOVABLE)
			continue;

		// 区域结束 PFN：取架构提供的最大 PFN 和当前起始 PFN 的较大值
		end_pfn = max(max_zone_pfn[i], start_pfn);
		// 设置当前区域的范围
		arch_zone_lowest_possible_pfn[i] = start_pfn;
		arch_zone_highest_possible_pfn[i] = end_pfn;

		// 下一个区域的起始 PFN 是当前区域的结束 PFN
		start_pfn = end_pfn;
	}
	// ZONE_MOVABLE 的架构范围在稍后确定（find_zone_movable_pfns_for_nodes）
	arch_zone_lowest_possible_pfn[ZONE_MOVABLE] = 0;
	arch_zone_highest_possible_pfn[ZONE_MOVABLE] = 0;

	/* Find the PFNs that ZONE_MOVABLE begins at in each node */
	// 初始化 zone_movable_pfn 数组，并确定每个节点上 ZONE_MOVABLE 的起始 PFN
	memset(zone_movable_pfn, 0, sizeof(zone_movable_pfn));
	find_zone_movable_pfns_for_nodes();

	/* Print out the zone ranges */
	// 打印区域 PFN 范围信息
	printk(KERN_INFO "Zone PFN ranges:\n");
	for (i = 0; i < MAX_NR_ZONES; i++) {
		if (i == ZONE_MOVABLE)
			continue;
		printk(KERN_INFO " %-8s ", zone_names[i]);
		if (arch_zone_lowest_possible_pfn[i] ==
				arch_zone_highest_possible_pfn[i])
			printk("empty\n");
		else
			printk(KERN_INFO "%0#10lx -> %0#10lx\n",
				arch_zone_lowest_possible_pfn[i],
				arch_zone_highest_possible_pfn[i]);
	}

	/* Print out the PFNs ZONE_MOVABLE begins at in each node */
	// 打印每个节点上 ZONE_MOVABLE 的起始 PFN
	printk(KERN_INFO "Movable zone start PFN for each node\n");
	for (i = 0; i < MAX_NUMNODES; i++) {
		if (zone_movable_pfn[i])
			printk(KERN_INFO " Node %d: %lu\n", i, zone_movable_pfn[i]);
	}

	/* Print out the early_node_map[] */
	// 打印早期内存 PFN 范围
	printk(KERN_INFO "Early memory PFN ranges\n");
	for_each_mem_pfn_range(i, MAX_NUMNODES, &start_pfn, &end_pfn, &nid)
		printk(KERN_INFO "   %3d: %0#10lx -> %0#10lx\n", nid, start_pfn, end_pfn);

	/* Initialise every node */
	// 验证页标志布局
	mminit_verify_pageflags_layout();
	// 确定最大节点 ID 数量
	setup_nr_node_ids();
	// 遍历所有在线节点
	for_each_online_node(nid) {
		pg_data_t *pgdat = NODE_DATA(nid);
		// 初始化节点的空闲区
		free_area_init_node(nid, NULL,
				find_min_pfn_for_node(nid), NULL);

		/* Any memory on that node */
		// 如果节点有实际存在的页，标记为 N_HIGH_MEMORY
		if (pgdat->node_present_pages)
			node_set_state(nid, N_HIGH_MEMORY);
		// 检查是否有常规内存 (ZONE_DMA, ZONE_NORMAL)
		check_for_regular_memory(pgdat);
	}
}

// 解析命令行参数中的核心内存大小（例如 kernelcore=）
static int __init cmdline_parse_core(char *p, unsigned long *core)
{
	unsigned long long coremem;
	if (!p)
		return -EINVAL;

	// 解析内存大小字符串（支持 K, M, G 后缀）
	coremem = memparse(p, &p);
	// 转换为页数
	*core = coremem >> PAGE_SHIFT;

	/* Paranoid check that UL is enough for the coremem value */
	// 检查页数是否超过 unsigned long 的最大值
	WARN_ON((coremem >> PAGE_SHIFT) > ULONG_MAX);

	return 0;
}

/*
 * kernelcore=size sets the amount of memory for use for allocations that
 * cannot be reclaimed or migrated.
 */
// 命令行参数处理函数：kernelcore=size
static int __init cmdline_parse_kernelcore(char *p)
{
	return cmdline_parse_core(p, &required_kernelcore);
}

/*
 * movablecore=size sets the amount of memory for use for allocations that
 * can be reclaimed or migrated.
 */
// 命令行参数处理函数：movablecore=size
static int __init cmdline_parse_movablecore(char *p)
{
	return cmdline_parse_core(p, &required_movablecore);
}

// 注册早期命令行参数处理函数
early_param("kernelcore", cmdline_parse_kernelcore);
early_param("movablecore", cmdline_parse_movablecore);

#endif /* CONFIG_HAVE_MEMBLOCK_NODE_MAP */

/**
 * set_dma_reserve - set the specified number of pages reserved in the first zone
 * @new_dma_reserve: The number of pages to mark reserved
 *
 * The per-cpu batchsize and zone watermarks are determined by present_pages.
 * In the DMA zone, a significant percentage may be consumed by kernel image
 * and other unfreeable allocations which can skew the watermarks badly. This
 * function may optionally be used to account for unfreeable pages in the
 * first zone (e.g., ZONE_DMA). The effect will be lower watermarks and
 * smaller per-cpu batchsize.
 */
// 设置在第一个区域（通常是 ZONE_DMA）中保留的页数，用于校准水位线和 per-cpu 批量大小
void __init set_dma_reserve(unsigned long new_dma_reserve)
{
	dma_reserve = new_dma_reserve;
}

// 初始化单个节点（非 NUMA 或早期启动阶段）
void __init free_area_init(unsigned long *zones_size)
{
	// 默认初始化节点 0
	free_area_init_node(0, zones_size,
			__pa(PAGE_OFFSET) >> PAGE_SHIFT, NULL); // 使用 PAGE_OFFSET 对应的 PFN 作为起始 PFN
}

// CPU 热插拔通知函数
static int page_alloc_cpu_notify(struct notifier_block *self,
				 unsigned long action, void *hcpu)
{
	int cpu = (unsigned long)hcpu;

	if (action == CPU_DEAD || action == CPU_DEAD_FROZEN) {
		// 如果 CPU 离线，排干该 CPU 的 LRU 列表
		lru_add_drain_cpu(cpu);
		// 排干该 CPU 的每 CPU 页列表 (pcp)
		drain_pages(cpu);

		/*
		 * Spill the event counters of the dead processor
		 * into the current processors event counters.
		 * This artificially elevates the count of the current
		 * processor.
		 */
		// 将离线 CPU 的 VM 事件计数器折叠到当前 CPU
		vm_events_fold_cpu(cpu);

		/*
		 * Zero the differential counters of the dead processor
		 * so that the vm statistics are consistent.
		 *
		 * This is only okay since the processor is dead and cannot
		 * race with what we are doing.
		 */
		// 清零离线 CPU 的差异计数器，以保持 VM 统计信息的一致性
		refresh_cpu_vm_stats(cpu);
	}
	return NOTIFY_OK;
}

// 页面分配器的初始化函数
void __init page_alloc_init(void)
{
	// 注册 CPU 热插拔通知器
	hotcpu_notifier(page_alloc_cpu_notify, 0);
}
/*
 * calculate_totalreserve_pages - called when sysctl_lower_zone_reserve_ratio
 * or min_free_kbytes changes.
 */
static void calculate_totalreserve_pages(void)
{
	struct pglist_data *pgdat; // NUMA节点数据结构指针
	unsigned long reserve_pages = 0; // 总保留页数
	enum zone_type i, j; // 区域类型索引

	// 遍历所有在线的NUMA节点
	for_each_online_pgdat(pgdat) {
		// 遍历该节点上的所有内存区域 (Zone)
		for (i = 0; i < MAX_NR_ZONES; i++) {
			struct zone *zone = pgdat->node_zones + i; // 当前区域
			unsigned long max = 0; // 当前区域计算出的最大保留页数

			/* Find valid and maximum lowmem_reserve in the zone */
			// 查找当前区域（zone i）为更高区域（zone j >= zone i）预留的最大低端内存页数
			for (j = i; j < MAX_NR_ZONES; j++) {
				if (zone->lowmem_reserve[j] > max)
					max = zone->lowmem_reserve[j];
			}

			/* we treat the high watermark as reserved pages. */
			// 将高水位线 (high watermark) 也视为保留页的一部分
			max += high_wmark_pages(zone);

			// 保留页数不能超过该区域的物理页数
			if (max > zone->present_pages)
				max = zone->present_pages;
			// 累加到总保留页数
			reserve_pages += max;
			/*
			 * Lowmem reserves are not available to
			 * GFP_HIGHUSER page cache allocations and
			 * kswapd tries to balance zones to their high
			 * watermark.  As a result, neither should be
			 * regarded as dirtyable memory, to prevent a
			 * situation where reclaim has to clean pages
			 * in order to balance the zones.
			 */
			// 将此值设置为脏页平衡的保留阈值
			// 低端内存预留和高水位线不应被视为可脏(dirtyable)内存
			// 以避免回收机制为了平衡区域而必须清理页面的情况
			zone->dirty_balance_reserve = max;
		}
	}
	// 更新全局的脏页平衡保留阈值和总保留页数
	dirty_balance_reserve = reserve_pages;
	totalreserve_pages = reserve_pages;
}

/*
 * setup_per_zone_lowmem_reserve - called whenever
 * sysctl_lower_zone_reserve_ratio changes.  Ensures that each zone
 * has a correct pages reserved value, so an adequate number of
 * pages are left in the zone after a successful __alloc_pages().
 */
static void setup_per_zone_lowmem_reserve(void)
{
	struct pglist_data *pgdat; // NUMA节点数据结构指针
	enum zone_type j, idx; // 区域类型索引

	// 遍历所有在线的NUMA节点
	for_each_online_pgdat(pgdat) {
		// 遍历每个区域 j (从 ZONE_DMA 到 ZONE_HIGHMEM)
		for (j = 0; j < MAX_NR_ZONES; j++) {
			struct zone *zone = pgdat->node_zones + j; // 当前区域 j
			unsigned long present_pages = zone->present_pages; // 区域 j 的总页数

			// 清零当前区域 j 为自身预留的页数 (lowmem_reserve[j])
			zone->lowmem_reserve[j] = 0;

			idx = j;
			// 从当前区域 j 开始，向前（更低端）迭代
			while (idx) {
				struct zone *lower_zone; // 更低端的区域指针

				idx--; // 迭代到更低端的区域 (idx < j)

				// 确保 lowmem_reserve_ratio 至少为 1
				if (sysctl_lowmem_reserve_ratio[idx] < 1)
					sysctl_lowmem_reserve_ratio[idx] = 1;

				lower_zone = pgdat->node_zones + idx;
				// 为更低端的区域 idx 设置为区域 j 预留的页数
				// 预留页数 = （当前已遍历区域的总页数 / 预留比例）
				lower_zone->lowmem_reserve[j] = present_pages /
					sysctl_lowmem_reserve_ratio[idx];
				// 累加更低端区域的页数到 present_pages，用于下一轮计算
				// 这里的 present_pages 实际上是所有比 idx 高或等于 idx 的区域的总页数
				present_pages += lower_zone->present_pages;
			}
		}
	}

	/* update totalreserve_pages */
	// 重新计算总保留页数
	calculate_totalreserve_pages();
}

/**
 * setup_per_zone_wmarks - called when min_free_kbytes changes
 * or when memory is hot-{added|removed}
 *
 * Ensures that the watermark[min,low,high] values for each zone are set
 * correctly with respect to min_free_kbytes.
 */
void setup_per_zone_wmarks(void)
{
	// 将 min_free_kbytes (单位：KB) 转换为页数 (pages_min)
	// (PAGE_SHIFT - 10) 是将 Kbytes 转换为 pages 的位移
	unsigned long pages_min = min_free_kbytes >> (PAGE_SHIFT - 10);
	unsigned long lowmem_pages = 0; // 低端内存区域的总页数
	struct zone *zone; // 区域指针
	unsigned long flags; // 用于保存中断状态

	/* Calculate total number of !ZONE_HIGHMEM pages */
	// 遍历所有区域，计算非 ZONE_HIGHMEM (即低端内存) 的总页数
	for_each_zone(zone) {
		if (!is_highmem(zone))
			lowmem_pages += zone->present_pages;
	}

	// 遍历所有区域，设置水位线
	for_each_zone(zone) {
		u64 tmp; // 64位临时变量，用于计算

		spin_lock_irqsave(&zone->lock, flags); // 获取区域锁并禁用中断

		// 计算该区域应该保留的最小页数 (基于区域大小比例)
		// tmp = (pages_min * zone->present_pages) / lowmem_pages
		tmp = (u64)pages_min * zone->present_pages;
		do_div(tmp, lowmem_pages); // 执行 64 位除法，结果在 tmp 中

		if (is_highmem(zone)) {
			/*
			 * __GFP_HIGH and PF_MEMALLOC allocations usually don't
			 * need highmem pages, so cap pages_min to a small
			 * value here.
			 *
			 * The WMARK_HIGH-WMARK_LOW and (WMARK_LOW-WMARK_MIN)
			 * deltas controls asynch page reclaim, and so should
			 * not be capped for highmem.
			 */
			int min_pages; // 高端内存区域的最小页数

			// 对高端内存的 WMARK_MIN 进行特殊限制
			min_pages = zone->present_pages / 1024;
			if (min_pages < SWAP_CLUSTER_MAX)
				min_pages = SWAP_CLUSTER_MAX;
			if (min_pages > 128)
				min_pages = 128;
			zone->watermark[WMARK_MIN] = min_pages; // 设置最小水位线
		} else {
			/*
			 * If it's a lowmem zone, reserve a number of pages
			 * proportionate to the zone's size.
			 */
			// 对于低端内存区域，设置最小水位线 (WMARK_MIN)
			zone->watermark[WMARK_MIN] = tmp;
		}

		// 设置低水位线 (WMARK_LOW) = WMARK_MIN + (WMARK_MIN / 4)
		zone->watermark[WMARK_LOW]  = min_wmark_pages(zone) + (tmp >> 2);
		// 设置高水位线 (WMARK_HIGH) = WMARK_MIN + (WMARK_MIN / 2)
		zone->watermark[WMARK_HIGH] = min_wmark_pages(zone) + (tmp >> 1);
		// 设置页迁移保留页数 (用于防止碎片化)
		setup_zone_migrate_reserve(zone);
		spin_unlock_irqrestore(&zone->lock, flags); // 释放区域锁并恢复中断
	}

	/* update totalreserve_pages */
	// 重新计算总保留页数
	calculate_totalreserve_pages();
}

/*
 * The inactive anon list should be small enough that the VM never has to
 * do too much work, but large enough that each inactive page has a chance
 * to be referenced again before it is swapped out.
 *
 * The inactive_anon ratio is the target ratio of ACTIVE_ANON to
 * INACTIVE_ANON pages on this zone's LRU, maintained by the
 * pageout code. A zone->inactive_ratio of 3 means 3:1 or 25% of
 * the anonymous pages are kept on the inactive list.
 *
 * total 	target 	  max
 * memory 	ratio 	  inactive anon
 * -------------------------------------
 * 10MB 	  1 	  5MB
 * 100MB 	  1 	  50MB
 * 1GB 	  3 	  250MB
 * 10GB 	 10 	 0.9GB
 * 100GB 	 31 	  3GB
 * 1TB 	101 	 10GB
 * 10TB 	320 	 32GB
 */
// 根据区域大小计算活动/非活动匿名页面的目标比例
static void __meminit calculate_zone_inactive_ratio(struct zone *zone)
{
	unsigned int gb, ratio; // 以 GB 为单位的区域大小，以及活动/非活动比例

	/* Zone size in gigabytes */
	// 计算区域大小（GB），(30 - PAGE_SHIFT) 将页数转换为 GBytes 的位移
	gb = zone->present_pages >> (30 - PAGE_SHIFT);
	if (gb)
		// 如果区域大小大于 0GB，比例 = sqrt(10 * GB)
		ratio = int_sqrt(10 * gb);
	else
		// 如果区域大小为 0GB，比例最小为 1 (1:1)
		ratio = 1;

	zone->inactive_ratio = ratio; // 设置区域的活动/非活动匿名页比例
}

// 初始化每个区域的活动/非活动匿名页比例
static void __meminit setup_per_zone_inactive_ratio(void)
{
	struct zone *zone;

	// 遍历所有区域并计算其比例
	for_each_zone(zone)
		calculate_zone_inactive_ratio(zone);
}

/*
 * Initialise min_free_kbytes.
 *
 * For small machines we want it small (128k min).  For large machines
 * we want it large (64MB max).  But it is not linear, because network
 * bandwidth does not increase linearly with machine size.  We use
 *
 * min_free_kbytes = 4 * sqrt(lowmem_kbytes), for better accuracy:
 * min_free_kbytes = sqrt(lowmem_kbytes * 16)
 *
 * which yields
 *
 * 16MB: 	512k
 * 32MB: 	724k
 * 64MB: 	1024k
 * 128MB: 	1448k
 * 256MB: 	2048k
 * 512MB: 	2896k
 * 1024MB: 	4096k
 * 2048MB: 	5792k
 * 4096MB: 	8192k
 * 8192MB: 	11584k
 * 16384MB: 16384k
 */
// 初始化每个区域的最小水位线 (min_free_kbytes)
int __meminit init_per_zone_wmark_min(void)
{
	unsigned long lowmem_kbytes; // 低端内存（包括 ZONE_DMA/ZONE_NORMAL）的总大小（KB）

	// 计算低端内存的总大小 (页数 * (PAGE_SIZE / 1024))
	lowmem_kbytes = nr_free_buffer_pages() * (PAGE_SIZE >> 10);

	// 根据经验公式计算 min_free_kbytes (KB): sqrt(lowmem_kbytes * 16)
	min_free_kbytes = int_sqrt(lowmem_kbytes * 16);
	// 设置最小值和最大值限制
	if (min_free_kbytes < 128)
		min_free_kbytes = 128; // 最小 128 KB
	if (min_free_kbytes > 65536)
		min_free_kbytes = 65536; // 最大 64 MB (65536 KB)

	// 根据计算出的 min_free_kbytes 设置每个区域的水位线
	setup_per_zone_wmarks();
	// 刷新区域统计阈值
	refresh_zone_stat_thresholds();
	// 设置每个区域的低端内存预留
	setup_per_zone_lowmem_reserve();
	// 设置每个区域的活动/非活动匿名页比例
	setup_per_zone_inactive_ratio();
	return 0;
}
module_init(init_per_zone_wmark_min) // 将此函数注册为模块初始化函数

/*
 * min_free_kbytes_sysctl_handler - just a wrapper around proc_dointvec() so
 * that we can call two helper functions whenever min_free_kbytes
 * changes.
 */
// sysctl 接口处理函数，用于处理 min_free_kbytes 的读写
int min_free_kbytes_sysctl_handler(ctl_table *table, int write,
	void __user *buffer, size_t *length, loff_t *ppos)
{
	int rc;

	// 调用默认的 proc_dointvec_minmax 来处理读写和范围检查
	rc = proc_dointvec_minmax(table, write, buffer, length, ppos);
	if (rc)
		return rc;

	// 如果是写入操作，重新设置每个区域的水位线
	if (write)
		setup_per_zone_wmarks();
	return 0;
}

#ifdef CONFIG_NUMA
// NUMA 配置下的 sysctl 接口处理函数，用于处理 min_unmapped_ratio 的读写
int sysctl_min_unmapped_ratio_sysctl_handler(ctl_table *table, int write,
	void __user *buffer, size_t *length, loff_t *ppos)
{
	struct zone *zone;
	int rc;

	// 调用默认的 proc_dointvec_minmax 来处理读写和范围检查
	rc = proc_dointvec_minmax(table, write, buffer, length, ppos);
	if (rc)
		return rc;

	// 遍历所有区域，根据新的比例计算并设置每个区域的最小未映射页数
	for_each_zone(zone)
		zone->min_unmapped_pages = (zone->present_pages *
				sysctl_min_unmapped_ratio) / 100; // 比例单位为百分之一
	return 0;
}

// NUMA 配置下的 sysctl 接口处理函数，用于处理 min_slab_ratio 的读写
int sysctl_min_slab_ratio_sysctl_handler(ctl_table *table, int write,
	void __user *buffer, size_t *length, loff_t *ppos)
{
	struct zone *zone;
	int rc;

	// 调用默认的 proc_dointvec_minmax 来处理读写和范围检查
	rc = proc_dointvec_minmax(table, write, buffer, length, ppos);
	if (rc)
		return rc;

	// 遍历所有区域，根据新的比例计算并设置每个区域的最小 slab 页数
	for_each_zone(zone)
		zone->min_slab_pages = (zone->present_pages *
				sysctl_min_slab_ratio) / 100; // 比例单位为百分之一
	return 0;
}
#endif

/*
 * lowmem_reserve_ratio_sysctl_handler - just a wrapper around
 * proc_dointvec() so that we can call setup_per_zone_lowmem_reserve()
 * whenever sysctl_lowmem_reserve_ratio changes.
 *
 * The reserve ratio obviously has absolutely no relation with the
 * minimum watermarks. The lowmem reserve ratio can only make sense
 * if in function of the boot time zone sizes.
 */
// sysctl 接口处理函数，用于处理 lowmem_reserve_ratio 的读写
int lowmem_reserve_ratio_sysctl_handler(ctl_table *table, int write,
	void __user *buffer, size_t *length, loff_t *ppos)
{
	proc_dointvec_minmax(table, write, buffer, length, ppos);
	// 无论读写，都重新设置每个区域的低端内存预留
	// (实际上只有写入后才需要重新设置，但 proc_dointvec_minmax 可能会更新)
	setup_per_zone_lowmem_reserve();
	return 0;
}

/*
 * percpu_pagelist_fraction - changes the pcp->high for each zone on each
 * cpu. 	It is the fraction of total pages in each zone that a hot per cpu pagelist
 * can have before it gets flushed back to buddy allocator.
 */

// sysctl 接口处理函数，用于处理 percpu_pagelist_fraction 的读写
int percpu_pagelist_fraction_sysctl_handler(ctl_table *table, int write,
	void __user *buffer, size_t *length, loff_t *ppos)
{
	struct zone *zone;
	unsigned int cpu;
	int ret;

	// 调用默认的 proc_dointvec_minmax 来处理读写和范围检查
	ret = proc_dointvec_minmax(table, write, buffer, length, ppos);
	// 如果不是写入操作或者处理出错，直接返回
	if (!write || (ret < 0))
		return ret;

	// 遍历所有有页面的区域
	for_each_populated_zone(zone) {
		// 遍历所有可能的 CPU
		for_each_possible_cpu(cpu) {
			unsigned long 	high;
			// 计算每个 CPU 的 Per-CPU Page List (PCP) 的高水位线 (high mark)
			// high = 区域总页数 / percpu_pagelist_fraction
			high = zone->present_pages / percpu_pagelist_fraction;
			// 设置 PCP 的高水位线
			setup_pagelist_highmark(
				per_cpu_ptr(zone->pageset, cpu), high);
		}
	}
	return 0;
}

int hashdist = HASHDIST_DEFAULT; // 系统哈希表分布策略的默认值

#ifdef CONFIG_NUMA
// 设置 hashdist 启动参数
static int __init set_hashdist(char *str)
{
	if (!str)
		return 0;
	// 从字符串中解析 hashdist 的值
	hashdist = simple_strtoul(str, &str, 0);
	return 1;
}
__setup("hashdist=", set_hashdist); // 将 set_hashdist 注册为内核启动参数处理函数
#endif

/*
 * allocate a large system hash table from bootmem
 * - it is assumed that the hash table must contain an exact power-of-2
 * quantity of entries
 * - limit is the number of hash buckets, not the total allocation size
 */
// 从 bootmem 分配一个大的系统哈希表
void *__init alloc_large_system_hash(const char *tablename,
					unsigned long bucketsize,
					unsigned long numentries,
					int scale,
					int flags,
					unsigned int *_hash_shift,
					unsigned int *_hash_mask,
					unsigned long limit)
{
	unsigned long long max = limit; // 最大桶数限制
	unsigned long log2qty, size; // log2(桶数)，总大小
	void *table = NULL; // 分配的哈希表指针

	/* allow the kernel cmdline to have a say */
	// 如果没有指定桶数 numentries，则进行计算
	if (!numentries) {
		/* round applicable memory size up to nearest megabyte */
		// 以页为单位获取内核总页数 (nr_kernel_pages)
		numentries = nr_kernel_pages;
		// 将页数向上取整到最接近的 MB 边界
		numentries += (1UL << (20 - PAGE_SHIFT)) - 1;
		numentries >>= 20 - PAGE_SHIFT;
		numentries <<= 20 - PAGE_SHIFT;

		/* limit to 1 bucket per 2^scale bytes of low memory */
		// 根据 scale (每 2^scale 字节内存对应一个桶) 调整桶数
		if (scale > PAGE_SHIFT)
			numentries >>= (scale - PAGE_SHIFT);
		else
			numentries <<= (PAGE_SHIFT - scale);

		/* Make sure we've got at least a 0-order allocation.. */
		if (unlikely(flags & HASH_SMALL)) {
			/* Makes no sense without HASH_EARLY */
			WARN_ON(!(flags & HASH_EARLY));
			if (!(numentries >> *_hash_shift)) {
				numentries = 1UL << *_hash_shift;
				BUG_ON(!numentries);
			}
		// 确保分配大小至少为一个页 (PAGE_SIZE)
		} else if (unlikely((numentries * bucketsize) < PAGE_SIZE))
			numentries = PAGE_SIZE / bucketsize;
	}
	// 向上取整到最近的 2 的幂次方作为桶数
	numentries = roundup_pow_of_two(numentries);

	/* limit allocation size to 1/16 total memory by default */
	// 如果未指定 max 限制 (limit=0)，则默认限制为总内存的 1/16
	if (max == 0) {
		max = ((unsigned long long)nr_all_pages << PAGE_SHIFT) >> 4; // (总页数 * PAGE_SIZE) / 16
		do_div(max, bucketsize); // 转换为桶数
	}
	// 限制最大桶数为 2^31 (约 20 亿)
	max = min(max, 0x80000000ULL);

	// 最终桶数不能超过最大限制
	if (numentries > max)
		numentries = max;

	// 计算桶数 numentries 的 log2 值 (即哈希位移)
	log2qty = ilog2(numentries);

	// 尝试分配内存，如果失败则减少桶数并重试
	do {
		size = bucketsize << log2qty; // 总大小 = 桶大小 * 桶数
		if (flags & HASH_EARLY)
			// HASH_EARLY 标志：使用 bootmem 分配，不 panic
			table = alloc_bootmem_nopanic(size);
		else if (hashdist)
			// hashdist 标志：使用 vmalloc 分配 (适用于跨 NUMA 节点分布)
			table = __vmalloc(size, GFP_ATOMIC, PAGE_KERNEL);
		else {
			/*
			 * If bucketsize is not a power-of-two, we may free
			 * some pages at the end of hash table which
			 * alloc_pages_exact() automatically does
			 */
			// 否则：尝试使用伙伴系统分配 (alloc_pages_exact)
			if (get_order(size) < MAX_ORDER) {
				table = alloc_pages_exact(size, GFP_ATOMIC);
				kmemleak_alloc(table, size, 1, GFP_ATOMIC);
			}
		}
	// 如果分配失败且大小大于一个页且 log2qty > 0，则减少 log2qty (即减半桶数) 并重试
	} while (!table && size > PAGE_SIZE && --log2qty);

	// 如果最终未能分配到内存，则 panic 报错
	if (!table)
		panic("Failed to allocate %s hash table\n", tablename);

	// 打印分配信息
	printk(KERN_INFO "%s hash table entries: %ld (order: %d, %lu bytes)\n",
			tablename,
			(1UL << log2qty), // 实际分配的桶数
			ilog2(size) - PAGE_SHIFT, // 实际分配的页阶
			size); // 实际分配的大小（字节）

	// 如果提供了指针，则返回哈希位移和掩码
	if (_hash_shift)
		*_hash_shift = log2qty;
	if (_hash_mask)
		*_hash_mask = (1 << log2qty) - 1;

	return table; // 返回分配的哈希表指针
}

/* Return a pointer to the bitmap storing bits affecting a block of pages */
// 获取存储页块标志位的位图指针
static inline unsigned long *get_pageblock_bitmap(struct zone *zone,
							unsigned long pfn)
{
#ifdef CONFIG_SPARSEMEM
	// 如果启用稀疏内存 (SPARSEMEM)，通过 pfn 找到对应的 mem_section，并返回其 pageblock_flags
	return __pfn_to_section(pfn)->pageblock_flags;
#else
	// 如果未启用稀疏内存，返回区域 zone 的 pageblock_flags
	return zone->pageblock_flags;
#endif /* CONFIG_SPARSEMEM */
}

// 计算给定 pfn 在页块位图中的起始位索引 (bit index)
static inline int pfn_to_bitidx(struct zone *zone, unsigned long pfn)
{
#ifdef CONFIG_SPARSEMEM
	// 稀疏内存： pfn 相对于内存段 (section) 起始 pfn 的偏移，然后计算页块索引
	pfn &= (PAGES_PER_SECTION-1);
	return (pfn >> pageblock_order) * NR_PAGEBLOCK_BITS;
#else
	// 非稀疏内存： pfn 相对于区域 zone_start_pfn (向下取整到页块边界) 的偏移
	pfn = pfn - round_down(zone->zone_start_pfn, pageblock_nr_pages);
	// 计算页块索引
	return (pfn >> pageblock_order) * NR_PAGEBLOCK_BITS;
#endif /* CONFIG_SPARSEMEM */
}
/**
 * get_pageblock_flags_group - Return the requested group of flags for the pageblock_nr_pages block of pages
 * @page: The page within the block of interest
 * @start_bitidx: The first bit of interest to retrieve
 * @end_bitidx: The last bit of interest
 * returns pageblock_bits flags
 */
unsigned long get_pageblock_flags_group(struct page *page,
					int start_bitidx, int end_bitidx)
{
	struct zone *zone; // 内存区域指针
	unsigned long *bitmap; // 页块标志位图指针
	unsigned long pfn, bitidx; // 页帧号，位图中该页块的起始位索引
	unsigned long flags = 0; // 结果标志位
	unsigned long value = 1; // 用于构建结果标志位的掩码，从 1 开始左移

	// 1. 获取相关信息
	zone = page_zone(page); // 获取页面所属的区域
	pfn = page_to_pfn(page); // 获取页帧号
	bitmap = get_pageblock_bitmap(zone, pfn); // 获取页块位图
	bitidx = pfn_to_bitidx(zone, pfn); // 获取该页块在位图中的起始位索引

	// 2. 遍历请求的位范围，从位图读取标志位
	for (; start_bitidx <= end_bitidx; start_bitidx++, value <<= 1)
		// 检查位图中的特定位是否设置
		if (test_bit(bitidx + start_bitidx, bitmap))
			// 如果设置，则在结果 flags 中设置对应的位
			flags |= value;

	return flags; // 返回读取的标志位组
}

/**
 * set_pageblock_flags_group - Set the requested group of flags for a pageblock_nr_pages block of pages
 * @page: The page within the block of interest
 * @flags: The flags to set
 * @start_bitidx: The first bit of interest
 * @end_bitidx: The last bit of interest
 */
void set_pageblock_flags_group(struct page *page, unsigned long flags,
					int start_bitidx, int end_bitidx)
{
	struct zone *zone; // 内存区域指针
	unsigned long *bitmap; // 页块标志位图指针
	unsigned long pfn, bitidx; // 页帧号，位图中该页块的起始位索引
	unsigned long value = 1; // 用于检查输入 flags 的掩码

	// 1. 获取相关信息
	zone = page_zone(page); // 获取页面所属的区域
	pfn = page_to_pfn(page); // 获取页帧号
	bitmap = get_pageblock_bitmap(zone, pfn); // 获取页块位图
	bitidx = pfn_to_bitidx(zone, pfn); // 获取该页块在位图中的起始位索引

	// 2. 边界检查 (确保 pfn 在区域范围内)
	VM_BUG_ON(pfn < zone->zone_start_pfn);
	VM_BUG_ON(pfn >= zone->zone_start_pfn + zone->spanned_pages);

	// 3. 遍历请求的位范围，设置或清除位图中的标志位
	for (; start_bitidx <= end_bitidx; start_bitidx++, value <<= 1)
		// 检查输入的 flags 中对应位是否设置
		if (flags & value)
			// 如果设置，则设置位图中的对应位
			__set_bit(bitidx + start_bitidx, bitmap);
		else
			// 如果未设置，则清除位图中的对应位
			__clear_bit(bitidx + start_bitidx, bitmap);
}

/*
 * This is designed as sub function...plz see page_isolation.c also.
 * set/clear page block's type to be ISOLATE.
 * page allocater never alloc memory from ISOLATE block.
 */

// 统计页块中不可移动 (immobile) 的页面数量
static int
__count_immobile_pages(struct zone *zone, struct page *page, int count)
{
	unsigned long pfn, iter, found; // 页帧号，迭代器，找到的不可移动页数
	/*
	 * For avoiding noise data, lru_add_drain_all() should be called
	 * If ZONE_MOVABLE, the zone never contains immobile pages
	 */
	// 如果是 ZONE_MOVABLE，则假定不包含不可移动页面，直接返回 true
	if (zone_idx(zone) == ZONE_MOVABLE)
		return true;

	// 如果页块的迁移类型已经是 MIGRATE_MOVABLE，则假定可移动
	if (get_pageblock_migratetype(page) == MIGRATE_MOVABLE)
		return true;

	pfn = page_to_pfn(page); // 获取页块起始页的页帧号
	// 遍历页块中的所有页面
	for (found = 0, iter = 0; iter < pageblock_nr_pages; iter++) {
		unsigned long check = pfn + iter; // 当前检查的页帧号

		// 检查页帧号是否有效且在当前内存段内
		if (!pfn_valid_within(check))
			continue;

		page = pfn_to_page(check); // 获取当前页面的 struct page

		// 如果页面的引用计数为 0
		if (!page_count(page)) {
			// 如果页面是伙伴系统中的空闲页
			if (PageBuddy(page))
				// 跳过整个空闲块，以加快速度
				iter += (1 << page_order(page)) - 1;
			continue;
		}

		// 如果页面不在 LRU 链表上，则被视为不可移动页
		if (!PageLRU(page))
			found++;
		/*
		 * If there are RECLAIMABLE pages, we need to check it.
		 * But now, memory offline itself doesn't call shrink_slab()
		 * and it still to be fixed.
		 */
		/*
		 * If the page is not RAM, page_count()should be 0.
		 * we don't need more check. This is an _used_ not-movable page.
		 *
		 * The problematic thing here is PG_reserved pages. PG_reserved
		 * is set to both of a memory hole page and a _used_ kernel
		 * page at boot.
		 */
		// 如果找到的不可移动页面数量超过允许的计数 (count)，则失败
		// count 通常是驱动报告的可释放页数
		if (found > count)
			return false;
	}
	// 如果所有不可移动页面都可以被驱动处理 (found <= count) 或没有不可移动页面，则返回 true
	return true;
}

// 检查页块是否可移除 (热移除) - 无需锁
bool is_pageblock_removable_nolock(struct page *page)
{
	struct zone *zone; // 区域指针
	unsigned long pfn; // 页帧号

	/*
	 * We have to be careful here because we are iterating over memory
	 * sections which are not zone aware so we might end up outside of
	 * the zone but still within the section.
	 * We have to take care about the node as well. If the node is offline
	 * its NODE_DATA will be NULL - see page_zone.
	 */
	// 如果页面所属的 NUMA 节点不在线，则不可移除
	if (!node_online(page_to_nid(page)))
		return false;

	zone = page_zone(page); // 获取页面所属区域
	pfn = page_to_pfn(page); // 获取页帧号

	// 检查 pfn 是否在区域的有效范围内
	if (zone->zone_start_pfn > pfn ||
			zone->zone_start_pfn + zone->spanned_pages <= pfn)
		return false;

	// 检查页块中是否有不可移动的页面 (允许 0 个不可移动页)
	return __count_immobile_pages(zone, page, 0);
}

// 设置页块的迁移类型为 MIGRATE_ISOLATE (隔离)
int set_migratetype_isolate(struct page *page)
{
	struct zone *zone; // 区域指针
	unsigned long flags, pfn; // 中断标志，页帧号
	struct memory_isolate_notify arg; // 内存隔离通知结构
	int notifier_ret; // 通知链返回值
	int ret = -EBUSY; // 默认返回忙

	zone = page_zone(page); // 获取页面所属区域

	spin_lock_irqsave(&zone->lock, flags); // 获取区域锁

	pfn = page_to_pfn(page);
	arg.start_pfn = pfn;
	arg.nr_pages = pageblock_nr_pages; // 页块大小
	arg.pages_found = 0; // 驱动程序发现的可隔离页数

	/*
	 * It may be possible to isolate a pageblock even if the
	 * migratetype is not MIGRATE_MOVABLE. The memory isolation
	 * notifier chain is used by balloon drivers to return the
	 * number of pages in a range that are held by the balloon
	 * driver to shrink memory. If all the pages are accounted for
	 * by balloons, are free, or on the LRU, isolation can continue.
	 * Later, for example, when memory hotplug notifier runs, these
	 * pages reported as "can be isolated" should be isolated(freed)
	 * by the balloon driver through the memory notifier chain.
	 */
	// 调用内存隔离通知链，让驱动程序报告可隔离的页面数
	notifier_ret = memory_isolate_notify(MEM_ISOLATE_COUNT, &arg);
	notifier_ret = notifier_to_errno(notifier_ret);
	if (notifier_ret)
		goto out;

	/*
	 * FIXME: Now, memory hotplug doesn't call shrink_slab() by itself.
	 * We just check MOVABLE pages.
	 */
	// 统计页块中不可移动页面的数量，并与驱动报告的可隔离页数 (arg.pages_found) 比较
	if (__count_immobile_pages(zone, page, arg.pages_found))
		ret = 0; // 如果不可移动页数 <= 驱动可隔离页数，则认为可以隔离

	/*
	 * immobile means "not-on-lru" paes. If immobile is larger than
	 * removable-by-driver pages reported by notifier, we'll fail.
	 */

out:
	if (!ret) {
		// 如果可以隔离 (ret == 0)
		set_pageblock_migratetype(page, MIGRATE_ISOLATE); // 设置迁移类型为 ISOLATE
		// 将页块内的空闲页从旧的空闲列表移动到新的 ISOLATE 空闲列表
		move_freepages_block(zone, page, MIGRATE_ISOLATE);
	}

	spin_unlock_irqrestore(&zone->lock, flags); // 释放区域锁
	if (!ret)
		// 如果成功隔离，清空所有 CPU 的 Per-CPU Page List (PCP)
		drain_all_pages();
	return ret; // 返回结果
}

// 取消页块的 MIGRATE_ISOLATE 状态
void unset_migratetype_isolate(struct page *page)
{
	struct zone *zone; // 区域指针
	unsigned long flags; // 中断标志

	zone = page_zone(page); // 获取页面所属区域
	spin_lock_irqsave(&zone->lock, flags); // 获取区域锁

	// 如果当前页块不是 ISOLATE 类型，则直接退出
	if (get_pageblock_migratetype(page) != MIGRATE_ISOLATE)
		goto out;

	// 设置迁移类型回 MIGRATE_MOVABLE (假设它最初是可移动的)
	set_pageblock_migratetype(page, MIGRATE_MOVABLE);
	// 将页块内的空闲页从 ISOLATE 空闲列表移动回 MOVABLE 空闲列表
	move_freepages_block(zone, page, MIGRATE_MOVABLE);
out:
	spin_unlock_irqrestore(&zone->lock, flags); // 释放区域锁
}

#ifdef CONFIG_MEMORY_HOTREMOVE
/*
 * All pages in the range must be isolated before calling this.
 */
// 移除已隔离页面范围的页面 (内存热移除)
void
__offline_isolated_pages(unsigned long start_pfn, unsigned long end_pfn)
{
	struct page *page; // 页面指针
	struct zone *zone; // 区域指针
	int order, i; // 伙伴阶数，循环计数器
	unsigned long pfn; // 页帧号
	unsigned long flags; // 中断标志

	/* find the first valid pfn */
	// 找到范围内的第一个有效页帧号
	for (pfn = start_pfn; pfn < end_pfn; pfn++)
		if (pfn_valid(pfn))
			break;
	if (pfn == end_pfn)
		return; // 范围为空或无有效页

	zone = page_zone(pfn_to_page(pfn)); // 获取页面所属区域
	spin_lock_irqsave(&zone->lock, flags); // 获取区域锁

	pfn = start_pfn;
	while (pfn < end_pfn) {
		if (!pfn_valid(pfn)) {
			pfn++;
			continue;
		}
		page = pfn_to_page(pfn);

		// 在调用此函数前，所有页面必须已被隔离，即引用计数为 0 且在伙伴系统中
		BUG_ON(page_count(page)); // 引用计数必须为 0
		BUG_ON(!PageBuddy(page)); // 必须是伙伴系统中的空闲页

		order = page_order(page); // 获取空闲块的阶数
#ifdef CONFIG_DEBUG_VM
		printk(KERN_INFO "remove from free list %lx %d %lx\n",
				pfn, 1 << order, end_pfn);
#endif
		// 1. 从伙伴系统的空闲列表移除
		list_del(&page->lru);
		// 2. 移除页面的伙伴阶数信息
		rmv_page_order(page);
		// 3. 更新区域统计信息
		zone->free_area[order].nr_free--; // 对应阶数的空闲块数量减一
		__mod_zone_page_state(zone, NR_FREE_PAGES,
					- (1UL << order)); // 区域总空闲页数减少
#ifdef CONFIG_HIGHMEM
		if (PageHighMem(page))
			totalhigh_pages -= 1 << order; // 如果是高端内存，更新高端页总数
#endif
		// 4. 将移除的页面设置为保留 (Reserved) 状态
		for (i = 0; i < (1 << order); i++)
			SetPageReserved((page+i));
		// 5. 移动到下一个空闲块
		pfn += (1 << order);
	}
	spin_unlock_irqrestore(&zone->lock, flags); // 释放区域锁
}
#endif

#ifdef CONFIG_MEMORY_FAILURE
// 检查给定页面是否为伙伴系统中的空闲页
bool is_free_buddy_page(struct page *page)
{
	struct zone *zone = page_zone(page); // 页面所属区域
	unsigned long pfn = page_to_pfn(page); // 页帧号
	unsigned long flags; // 中断标志
	int order; // 伙伴阶数

	spin_lock_irqsave(&zone->lock, flags); // 获取区域锁
	// 从 0 阶开始，检查页面是否是一个空闲块的头部
	for (order = 0; order < MAX_ORDER; order++) {
		// 计算该页帧号 pfn 对应的 order 阶空闲块的头部页帧号
		struct page *page_head = page - (pfn & ((1 << order) - 1));

		// 检查页头部是否设置了 PageBuddy 标志，并且其阶数是否大于或等于当前检查的 order 阶
		if (PageBuddy(page_head) && page_order(page_head) >= order)
			break; // 找到了，是空闲页
	}
	spin_unlock_irqrestore(&zone->lock, flags); // 释放区域锁

	return order < MAX_ORDER; // 如果 order 小于 MAX_ORDER，表示找到了，是空闲页
}
#endif

// 用于跟踪输出的页面标志位名称数组
static struct trace_print_flags pageflag_names[] = {
	{1UL << PG_locked, 		"locked" 	}, // 页面被锁定
	{1UL << PG_error, 		"error" 	}, // 页面存在 I/O 错误
	{1UL << PG_referenced, 		"referenced" 	}, // 页面被引用过
	{1UL << PG_uptodate, 		"uptodate" 	}, // 页面数据是最新的
	{1UL << PG_dirty, 		"dirty" 	}, // 页面数据已被修改
	{1UL << PG_lru, 		"lru" 		}, // 页面在 LRU 链表上
	{1UL << PG_active, 		"active" 	}, // 页面在活动 LRU 链表上
	{1UL << PG_slab, 		"slab" 		}, // 页面属于 slab 或 slub
	{1UL << PG_owner_priv_1, 	"owner_priv_1" 	}, // 驱动私有标志 1
	{1UL << PG_arch_1, 		"arch_1" 	}, // 架构私有标志 1
	{1UL << PG_reserved, 		"reserved" 	}, // 页面被保留 (不可交换)
	{1UL << PG_private, 		"private" 	}, // 页面有私有数据 (通常用于块设备)
	{1UL << PG_private_2, 		"private_2" 	}, // 驱动私有标志 2
	{1UL << PG_writeback, 		"writeback" 	}, // 页面正在被写回磁盘
#ifdef CONFIG_PAGEFLAGS_EXTENDED
	{1UL << PG_head, 		"head" 		}, // 复合页的头部
	{1UL << PG_tail, 		"tail" 		}, // 复合页的尾部
#else
	{1UL << PG_compound, 		"compound" 	}, // 复合页 (大页)
#endif
	{1UL << PG_swapcache, 		"swapcache" 	}, // 页面在交换缓存中
	{1UL << PG_mappedtodisk, 	"mappedtodisk" 	}, // 页面映射到磁盘上的文件
	{1UL << PG_reclaim, 		"reclaim" 	}, // 页面正在被回收
	{1UL << PG_swapbacked, 		"swapbacked" 	}, // 页面有交换空间支持
	{1UL << PG_unevictable, 	"unevictable" 	}, // 页面不可被换出
#ifdef CONFIG_MMU
	{1UL << PG_mlocked, 		"mlocked" 	}, // 页面通过 mlock() 被锁定
#endif
#ifdef CONFIG_ARCH_USES_PG_UNCACHED
	{1UL << PG_uncached, 		"uncached" 	}, // 页面是不可缓存的
#endif
#ifdef CONFIG_MEMORY_FAILURE
	{1UL << PG_hwpoison, 		"hwpoison" 	}, // 页面被硬件毒化 (损坏)
#endif
	{-1UL, 				NULL 		}, // 结束标记
};

// 打印页面标志位
static void dump_page_flags(unsigned long flags)
{
	const char *delim = ""; // 分隔符
	unsigned long mask; // 标志位掩码
	int i; // 循环计数器

	printk(KERN_ALERT "page flags: %#lx(", flags); // 打印原始标志位

	/* remove zone id */
	// 移除区域 ID (在 NR_PAGEFLAGS 之上的位)
	flags &= (1UL << NR_PAGEFLAGS) - 1;

	// 遍历标志位名称数组，打印已设置的标志
	for (i = 0; pageflag_names[i].name && flags; i++) {

		mask = pageflag_names[i].mask;
		// 检查标志位是否设置
		if ((flags & mask) != mask)
			continue;

		flags &= ~mask; // 清除已打印的标志位
		printk("%s%s", delim, pageflag_names[i].name); // 打印标志位名称
		delim = "|"; // 设置分隔符
	}

	/* check for left over flags */
	// 检查是否有未识别的标志位
	if (flags)
		printk("%s%#lx", delim, flags);

	printk(")\n");
}

// 打印 struct page 的详细信息
void dump_page(struct page *page)
{
	printk(KERN_ALERT
			"page:%p count:%d mapcount:%d mapping:%p index:%#lx\n",
		page, atomic_read(&page->_count), page_mapcount(page),
		page->mapping, page->index); // 打印页面地址、引用计数、映射计数、mapping、索引
	dump_page_flags(page->flags); // 打印页面的标志位
	mem_cgroup_print_bad_page(page); // 打印 cgroup 相关的调试信息 (如果适用)
}
