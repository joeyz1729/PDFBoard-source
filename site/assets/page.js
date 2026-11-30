// Progressive enhancement: all content remains visible without JavaScript.
if (!matchMedia('(prefers-reduced-motion: reduce)').matches && 'IntersectionObserver' in window) {
  const observer = new IntersectionObserver(entries => {
    for (const entry of entries) {
      if (!entry.isIntersecting) continue;
      entry.target.classList.add('entering');
      observer.unobserve(entry.target);
    }
  }, { threshold: .12 });
  document.querySelectorAll('.chapter h2, .chapter h3, .chapter figure, .chapter .intro, .chapter .checklist, .chapter .facts').forEach(el => observer.observe(el));
}
